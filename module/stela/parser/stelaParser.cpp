#include "stela/parser/stelaParser.hpp"
#include "stela/ast.hpp"
#include "stela/parser/bison/stelaLowparser.hpp"
#include "stela/parser/bison/stelaLowscanner.hpp"
#include "stela/parser/bison/stelaTokenScan.hpp"
#include "stela/ast/emptyStela.hpp"
#include <algorithm>
#include <cctype>

std::string getStelaTokenName(int tok);

namespace by {

    using std::string;

    BY_DEF_ME(stelaParser)

    nint me::_onScan(ZZSTYPE* val, ZZLTYPE* loc, zzscan_t scanner) {
        int tok = _mode->onScan(*this, val, loc, scanner);
        // _isIgnoreWhitespace only affects logic only when whitespaces follows one of ', { . etc.. '
        // otherwise, parser ignore _isIgnoreWhitespace flag and set back to normal state.
        if(_isIgnoreWhitespace && tok == NEWLINE) return SCAN_AGAIN;
        _isIgnoreWhitespace = false;

        switch(tok) {
            case SCAN_MODE_NORMAL: setScan<stelaNormalScan>(); return SCAN_AGAIN;
            case SCAN_MODE_INDENT: setScan<stelaIndentScan>(); return SCAN_AGAIN;
            case SCAN_MODE_INDENT_IGNORE: _isIgnoreWhitespace = true; return SCAN_AGAIN;
            case SCAN_MODE_END: tok = 0; break;
            case INDENT: onTokenIndent(); break;
            case DEDENT: onTokenDedent(); break;
            case NEWLINE: _state.onTokenNewLine(_indents.size()); break;
        }

        std::string tokName = getStelaTokenName(tok);
        BY_DI("stela: dispatcher[%d] (token: \"%s\" [%d]) at %d,%d", _dispatcher.len(), tokName, tok, loc->start.row,
            loc->start.col);

        return tok;
    }

    nint me::onScan(stelaParser& ev, ZZSTYPE* val, ZZLTYPE* loc, zzscan_t scanner, nbool& isBypass) {
        int tok;
        do
            // why do you put redundant _onScan() func?:
            //  because of definately, clang++ bug. when I use continue at switch statement inside
            //  of do-while loop here, it doesn't work like usual 'continue' keyword does, but it
            //  does like 'break'.
            tok = _onScan(val, loc, scanner);
        while(tok == SCAN_AGAIN);

        return tok;
    }

    nint me::onTokenEndOfFile() {
        BY_DI("tokenEvent: onTokenEndOfFile() indents.size()=%d", _indents.size());
        ncnt depth = _indents.size();
        if(depth <= 1) _dispatcher.add(SCAN_MODE_END);
        else _dispatcher.addFront(onDedent(_indents.front(), SCAN_MODE_END));

        BY_DI("tokenEvent: onEndOfFile: finalize by adding 'NEWLINE', then dispatch end-of-file.");
        _state.onTokenNewLine(depth);
        return NEWLINE;
    }

    nint me::onTokenColon(nint tok) {
        _dedent.useLater();
        return tok;
    }

    nint me::onTokenNewLine(nint tok) {
        BY_DI("tokenEvent: onNewLine: _isIgnoreWhitespace=%s, _indents.size()=%d", _isIgnoreWhitespace,
            _indents.size());

        if(!_isIgnoreWhitespace && _indents.size() >= 1) _dispatcher.add(SCAN_MODE_INDENT);
        _dedent.rel();
        return tok;
    }

    nbool me::_isLineContent(nint tok) {
        switch(tok) {
            case SCAN_AGAIN:
            case SCAN_EXIT:
            case SCAN_MODE_NORMAL:
            case SCAN_MODE_INDENT:
            case SCAN_MODE_INDENT_IGNORE:
            case SCAN_MODE_END:
            case NEWLINE:
            case INDENT:
            case DEDENT:
            case ENDOFFILE: return false;
        }
        return tok > 0;
    }

    void me::onComment(const nchar* text) { _state.onComment(_indents.size(), text); }

    stela* me::onLineComment(const std::string& text) { return new emptyStela(text); }

    nint me::onTokenComma(nint tok) { return _onTokenEndOfInlineBlock(onIgnoreIndent(tok)); }

    void me::onTokenIndent() { _state.onTokenIndentOrDedent(_indents.size()); }

    void me::onTokenDedent() {
        _indents.pop_back();
        _state.onTokenIndentOrDedent(_indents.size());
    }

    stela* me::onDefAssign(const std::string& name, stela* rhs) {
        WHEN_NUL(rhs).err("rhs is nul").ret(nullptr);

        rhs->setName(name);
        return _state.onLeave(_indents.size(), rhs);
    }

    nint me::_onTokenEndOfInlineBlock(nint tok) {
        WHEN(!_dedent.canDedent()) .ret(tok);

        BY_DI("tokenEvent: onTokenEndOfInlineBlock: '%c' [%d] use smart dedent!", (char) tok, tok);
        _dispatcher.addFront(tok);
        return _dedent.dedent();
    }

    nint me::onIndent(ncnt col, nint tok) {
        BY_DI("tokenEvent: onIndent(col: %d, tok: %d) indents.size()=%d", col, tok, _indents.size());
        _indents.push_back(col);
        _dispatcher.add(tok);
        return INDENT;
    }

    nint me::onDedent(ncnt col, nint tok) {
        BY_DI("tokenEvent: onDedent(col: %d, tok: %d) indents.size()=%d", col, tok, _indents.size());
        WHEN(_indents.empty()) .ret(tok);

        for(nidx n = _indents.size() - 2; n > 0; n--) {
            ncnt indentLv = _indents[n];
            if(indentLv <= col) break;
            BY_DI("tokenEvent: onDedent: make new `DEDENT` token to reduce indent lv from %d[%d]", n, indentLv);
            _dispatcher.add(DEDENT);
        }

        _dispatcher.add(tok);
        return DEDENT;
    }

    nchar me::onScanUnexpected(const nchar* token) {
        report("unexpected_tok");
        return token[0];
    }

    nint me::onIgnoreIndent(nint tok) {
        _dispatcher.add(SCAN_MODE_INDENT_IGNORE);
        return tok;
    }

    stela* me::onDefBlock() { return new defStela(); }

    stela* me::onDefBlock(stela* stmt) { return onDefBlock(onDefBlock(), stmt); }

    stela* me::onDefBlock(stela* s, stela* stmt) {
        WHEN_NUL(s).err("s is nul").ret(new defStela());
        WHEN_NUL(stmt).err("stmt is nul").ret(s);

        s->put(stmt);
        return s;
    }

    verStela* me::onVer(const std::string& version) {
        verStela* new1 = new verStela(version);
        _state.onLeave(_indents.size(), new1);
        return new1;
    }

    stela* me::onDefProp(const std::string& name, stela& rhs) {
        rhs.setName(name);
        return &rhs;
    }

    stela* me::onDefArray() { return _state.onLeave(_indents.size(), new arrStela()); }

    stela* me::onDefArray(stela& elems) { return _state.onLeave(_indents.size(), &elems); }

    stela* me::onDefArrayElem(stela& elem) {
        stela* ret = new arrStela();
        _addElem(*ret, elem);
        return ret;
    }

    stela* me::onDefArrayElem(stela& arr, stela& elem) {
        WHEN_NUL(arr.cast<arrStela>()).ret(nullptr);
        _addElem(arr, elem);
        return &arr;
    }

    stela* me::onDefArrayField(stela& arr, stela& field) {
        defStela& last = arr.sub(arr.len() - 1).cast<defStela>() OR_DO {
            report("a field in an array needs `def:` before it");
            return &arr;
        }

        // like a dangling else, a field goes to the nearest def: a one-line def nested at the end
        // of a `def:` takes whatever follows it.
        defStela* to = &last;
        while(defStela* inner = to->len() ? to->sub(to->len() - 1).cast<defStela>() : nullptr)
            to = inner;
        to->put(field);
        return &arr;
    }

    void me::_addElem(stela& arr, stela& elem) {
        // elements arrive nameless: put() would key them all on "" and each would
        // overwrite the last.
        elem.setName(std::to_string(arr.len()));
        arr.put(elem);
    }

    stela* me::onDefOrigin(const std::string& name, stela& blk) {
        blk.setName(name);
        return _state.onLeave(_indents.size(), &blk);
    }

    stela* me::onCompilationUnit(stela* root) {
        WHEN_NUL(root).err("subpod is null").ret(nullptr);

        _root.bind(root);
        root->setName("root");
        return _state.onLeave(_indents.size(), root);
    }

    void me::onParseErr(const std::string& msg, const nchar* symbolName) { report(msg + " -> " + symbolName); }

    me::stelaParser(): _mode(nullptr), _isIgnoreWhitespace(false) { rel(); }

    stelaTokenDispatcher& me::getDispatcher() { return _dispatcher; }

    std::vector<ncnt>& me::getIndents() { return _indents; }

    tstr<stela> me::parseFromFile(const std::string& path) {
        std::ifstream fout(path);
        if(fout.fail()) {
            // there is no file.
            report(path + " not exist.");
            return nullptr;
        }

        std::stringstream buf;
        buf << fout.rdbuf();
        return parse(buf.str());
    }

    tstr<stela> me::parseFromFile(const nchar* path) {
        WHEN_NUL(path).ret(nullptr);
        return parseFromFile(std::string(path));
    }

    std::string me::_removeCRLF(const std::string& codes) {
        size_t from = 0, at = codes.find("\r\n");
        WHEN(at == std::string::npos) .ret(codes);

        std::string ret;
        ret.reserve(codes.size());
        for(; at != std::string::npos; at = codes.find("\r\n", from)) {
            ret.append(codes, from, at - from);
            from = at + 1; // keeps the LF.
        }
        ret.append(codes, from, std::string::npos);

        return ret;
    }

    tstr<stela> me::parse(const std::string& codes) {
        _prepare();

        zzscan_t scanner;
        zzlex_init_extra(this, &scanner);

        const std::string stripped = _removeCRLF(codes);
        yy_buffer_state& bufState = (YY_BUFFER_STATE) _scanString(stripped.c_str(), scanner) OR.ret(nullptr);

        // fix Flex Bug here:
        //  when zz_scan_string get called, it returns bufState after malloc it.
        //  but some variables wasn't initialized. zz_bs_lineno(used to calculate
        //  current cursor position) is one of them.
        bufState.yy_bs_lineno = bufState.yy_bs_column = 0;
        zz_switch_to_buffer(&bufState, scanner);

#if ZZDEBUG
        // zzset_debug(1, scanner); // For Flex (no longer a global, but rather a member of)
        // zzdebug = 1;             // For Bison (still global, even in a reentrant)
#endif

        int res = zzparse(scanner);
        if(res) report("parsing has error");

        zz_delete_buffer(&bufState, scanner);
        zzlex_destroy(scanner);

        return _finalize();
    }

    tstr<stela> me::parse(const nchar* codes) {
        WHEN_NUL(codes).ret(nullptr);
        return parse(std::string(codes));
    }

    nbool me::isInit() const { return _mode; }

    void me::rel() {
        _states.clear();
        _states.push_back(0); // 0 for default state
        _dedent.rel();
        _prepare();
    }

    void me::_prepare() {
        _mode = nullptr;
        _root.rel();
        _isIgnoreWhitespace = false;
        _dispatcher.rel();
        _indents.clear();
        _state.rel();
    }

    int me::pushState(int newState) {
        BY_I("push state %d -> %d", _states.back(), newState);
        _states.push_back(newState);
        return _states.back();
    }

    int me::popState() {
        int previous = _states.back();
        _states.pop_back();
        BY_I("pop state %d -> %d", previous, _states.back());
        return _states.back();
    }

    void me::report(const std::string& msg) { _errs.push_back(msg); }

    void* me::_scanString(const nchar* src, void* scanner) {
        if(!src || src[0] == '\0') {
            report("src is empty");
            return nullptr;
        }

        return zz_scan_string((nchar*) src, (zzscan_t) scanner);
    }

    tstr<stela> me::_finalize() {
        ncnt size = _errs.size();
        WHEN(size <= 0) .ret(_root);

        BY_I("stela: total %d errors found.", size);
        for(const auto& e: _errs)
            BY_I("stela: ERR: %s", e);
        return nullptr;
    }
} // namespace by

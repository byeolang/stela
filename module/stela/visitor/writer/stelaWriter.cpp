#include "stela/visitor/writer/stelaWriter.hpp"
#include "stela/ast.hpp"
#include <fstream>

namespace by {

    BY(DEF_ME(stelaWriter))

    namespace {
        std::string _comment(const stela& s, nbool putNewLineIfComment) {
            if(s.getComment().empty()) return ::by ::__clog_when__ ::get().ret("");

            return " #" + s.getComment() + (putNewLineIfComment ? "\n" : "");
        }
    }

    std::string me::write(stela& root) {
        _ss.str("");
        _ss.clear();

        WHEN(!root.isRoot() || !root.cast<defStela>())
            .err("only a root block is available for code generation").ret("");

        work(root);
        _ss << _comment(root, true);
        return _ss.str();
    }

    nbool me::writeFile(stela& root, const std::string& path) {
        WHEN(!root.isRoot() || !root.cast<defStela>())
            .err("only a root block is available for code generation").ret(false);

        std::ofstream fout(path);
        if(!fout.is_open()) {
            BY_I("cannot open '%s' for writing", path.c_str());
            return false;
        }
        fout << write(root);
        return fout.good();
    }

    nbool me::onVisit(const stelaVisitInfo& i, defStela& it) {
        WHEN(it.isRoot()) .ret(true); // writer need to omit `def` keyword for root element.
        nbool isElem = i.parent->cast<arrStela>();
        switch(_modeOf(i.parent)) {
            case NORMAL:
                // a def with nothing inside needs the colon: `def a` alone does not parse.
                _ss << _indent(i.depth) << "def " << it.getName() << (it.len() ? "" : ":") << _close(i, it);
                return true;
            case ROW:
                _ss << _indent(i.depth);
                if(_isFlat(it)) break;

                // the block form, for what one line cannot hold: its fields follow on their own lines.
                _ss << "def" << _comment(it, false) << "\n";
                return true;
            case INLINE: break;
        }

        // only an element itself goes without a name: a def nested in it keeps one.
        if(isElem) _ss << "def:";
        else _ss << "def " << it.getName() << ":";
        if(it.len()) _ss << " ";
        return true;
    }

    void me::onLeave(const stelaVisitInfo& i, defStela& it) {
        WHEN(it.isRoot()) .ret();
        mode m = _modeOf(i.parent);
        WHEN(m == NORMAL || (m == ROW && !_isFlat(it))) .ret();

        // a one-line def closes like any other element, but only once its fields are out.
        _ss << _close(i, it);
    }

    nbool me::onVisit(const stelaVisitInfo& i, valStela& it) {
        _open(i, it) << it.asStr() << _close(i, it);
        return true;
    }

    nbool me::onVisit(const stelaVisitInfo& i, strStela& it) {
        _open(i, it) << "\"" << it.asStr() << "\"" << _close(i, it);
        return true;
    }

    nbool me::onVisit(const stelaVisitInfo& i, arrStela& it) {
        _open(i, it) << (_isFlat(it) ? "{" : "{\n");
        return true;
    }

    nbool me::onVisit(const stelaVisitInfo& i, emptyStela& it) {
        const auto& comment = it.getComment();
        WHEN(comment.empty()) .ret(true);

        _ss << comment << "\n";
        return true;
    }

    void me::onLeave(const stelaVisitInfo& i, arrStela& it) {
        if(!_isFlat(it)) _ss << _indent(i.depth);
        _ss << "}" << _close(i, it);
    }

    std::stringstream& me::_open(const stelaVisitInfo& i, stela& it) {
        mode m = _modeOf(i.parent);
        if(m != INLINE) _ss << _indent(i.depth);
        // an element has no name of its own: a comma separates it from the previous one.
        WHEN(i.parent TO(template cast<arrStela>())) .ret(_ss);

        _ss << it.getName() << " := ";
        return _ss;
    }

    std::string me::_close(const stelaVisitInfo& i, stela& it) {
        switch(_modeOf(i.parent)) {
            case INLINE: {
                WHEN(it.getComment().empty()) .ret(i.isLast() ? "" : ", ");

                std::string comma = i.isLast() ? "" : ",";
                return comma + _comment(it, true);
            }
            // every row ends with a comma, which lets the next line go on with the array.
            case ROW: return "," + _comment(it, false) + "\n";
            case NORMAL: break;
        }
        return _comment(it, false) + "\n";
    }

    me::mode me::_modeOf(const stela* parent) {
        WHEN_NUL(parent).ret(NORMAL);
        const arrStela* arr = parent->cast<arrStela>();
        WHEN(arr) .ret(_isFlat(*arr) ? INLINE : ROW);

        // fields of a def follow how the def itself is written.
        switch(_modeOf(parent->getParent())) {
            case INLINE: return INLINE;
            case ROW: return _isFlat(*parent) ? INLINE : NORMAL;
            case NORMAL: break;
        }
        return NORMAL;
    }

    nbool me::_isFlat(const stela& it) {
        // a field after a nested def would join that def once read back, and so would a second one.
        nbool isDef = it.cast<defStela>();
        for(ncnt n = 0; n < it.len(); n++) {
            const stela& sub = it.sub(n);
            WHEN(isDef && sub.cast<defStela>() && n != it.len() - 1) .ret(false);
            WHEN(!_isFlat(sub)) .ret(false);
        }
        return true;
    }

    std::string me::_indent(nint depth) {
        // write() rejects any stela instance which is not root. so depth is always >= 1 here and the
        // subtraction cannot underflow.
        return std::string((depth - 1) * 4, ' ');
    }
} // namespace by

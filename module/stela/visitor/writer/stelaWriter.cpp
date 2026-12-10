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
        if(_isElem(i.parent)) {
            // only an element itself goes without a name: a def nested in it keeps one.
            if(!i.parent->cast<arrStela>()) _ss << "def " << it.getName() << ":";
            else _ss << "def:";
            if(it.len()) _ss << " ";
            return true;
        }

        // a def with nothing inside needs the colon: `def a` alone does not parse.
        _ss << _indent(i.depth) << "def " << it.getName() << (it.len() ? "" : ":") << _close(i, it);
        return true;
    }

    void me::onLeave(const stelaVisitInfo& i, defStela& it) {
        WHEN(!_isElem(i.parent)) .ret();

        // an anonymous def closes like any other element, but only once its fields are out.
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
        _open(i, it) << "{";
        return true;
    }

    nbool me::onVisit(const stelaVisitInfo& i, emptyStela& it) {
        const auto& comment = it.getComment();
        WHEN(comment.empty()) .ret(true);

        _ss << comment << "\n";
        return true;
    }

    void me::onLeave(const stelaVisitInfo& i, arrStela& it) { _ss << "}" << _close(i, it); }

    std::stringstream& me::_open(const stelaVisitInfo& i, stela& it) {
        // an element has no name of its own: a comma separates it from the previous one.
        WHEN(i.parent TO(template cast<arrStela>())) .ret(_ss); // if `it` is a element of an array,
        if(!_isElem(i.parent)) _ss << _indent(i.depth);

        _ss << it.getName() << " := ";
        return _ss;
    }

    std::string me::_close(const stelaVisitInfo& i, stela& it) {
        if(_isElem(i.parent)) {
            WHEN(it.getComment().empty()) .ret(i.isLast() ? "" : ", ");

            std::string comma = i.isLast() ? "" : ",";
            return comma + _comment(it, true);
        }

        return _comment(it, false) + "\n";
    }

    nbool me::_isElem(const stela* parent) {
        // everything inside an array is written on the array's line, fields of a `def:` included.
        for(; parent; parent = parent->getParent())
            WHEN(parent->cast<arrStela>()) .ret(true);
        return false;
    }

    std::string me::_indent(nint depth) {
        // write() rejects any stela instance which is not root. so depth is always >= 1 here and the
        // subtraction cannot underflow.
        return std::string((depth - 1) * 4, ' ');
    }
} // namespace by

#include "test/byeolTest.hpp"
#include "clog/enablesZone.hpp"
#include <sstream>

using namespace std;
using namespace by;

struct arrStelaTest: public byeolTest {};

TEST_F(arrStelaTest, parseKeepsEveryElement) {
    tstr<stela> root = stelaParser().parse("deps := {10, 20, 30}\n");
    ASSERT_TRUE(root);

    stela& deps = root->sub("deps");
    ASSERT_TRUE(deps.isExist());
    ASSERT_TRUE(deps.cast<arrStela>() != nullptr);

    // every element survives. previously they all keyed on "" and overwrote one another.
    ASSERT_EQ(deps.len(), 3);
    ASSERT_EQ(deps.sub(0).asInt(), 10);
    ASSERT_EQ(deps.sub(1).asInt(), 20);
    ASSERT_EQ(deps.sub(2).asInt(), 30);
}

TEST_F(arrStelaTest, singleElementKeepsItsValue) {
    // `new stela{elem}` used to bind the copy ctor and slice the valStela away.
    tstr<stela> root = stelaParser().parse("only := {42}\n");
    ASSERT_TRUE(root);

    stela& only = root->sub("only");
    ASSERT_EQ(only.len(), 1);
    ASSERT_EQ(only.sub(0).asInt(), 42);
}

TEST_F(arrStelaTest, duplicatedElementsAreKept) {
    tstr<stela> root = stelaParser().parse("dup := {7, 7, 7}\n");
    ASSERT_TRUE(root);

    ASSERT_EQ(root->sub("dup").len(), 3);
}

TEST_F(arrStelaTest, indexOrderSurvivesPastTen) {
    // sorted by name, "10" lands ahead of "2" and sub(2) returns the wrong element.
    // insertion order is what keeps this right.
    std::stringstream ss;
    ss << "big := {";
    for(nint n = 0; n < 12; ++n) {
        if(n) ss << ", ";
        ss << n * 100;
    }
    ss << "}\n";

    tstr<stela> root = stelaParser().parse(ss.str());
    ASSERT_TRUE(root);

    stela& big = root->sub("big");
    ASSERT_EQ(big.len(), 12);
    for(nint n = 0; n < 12; ++n)
        ASSERT_EQ(big.sub(n).asInt(), n * 100);
}

TEST_F(arrStelaTest, iteratorWalksInIndexOrder) {
    tstr<stela> root = stelaParser().parse("big := {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}\n");
    ASSERT_TRUE(root);

    nint expect = 0;
    for(auto& e: root->sub("big")) {
        stela& elem = e.get() OR_CONTINUE;
        ASSERT_EQ(elem.asInt(), expect);

        ASSERT_STREQ(elem.getName().c_str(), std::to_string(expect).c_str());
        expect++;
    }
    ASSERT_EQ(expect, 12);
}

TEST_F(arrStelaTest, namedChildrenKeepInsertionOrder) {
    // these used to come back alphabetically, which reordered a file on every write and
    // made "the last entry is the newest" false.
    tstr<stela> root = stelaParser().parse("zebra := 1\napple := 2\nmango := 3\n");
    ASSERT_TRUE(root);

    std::string names;
    for(auto& e: *root)
        names += e->getName() + " ";
    ASSERT_STREQ(names.c_str(), "zebra apple mango ");
}

TEST_F(arrStelaTest, mixedTypesAndStrings) {
    tstr<stela> root = stelaParser().parse("mix := {1, \"two\", true, 3.5}\n");
    ASSERT_TRUE(root);

    stela& mix = root->sub("mix");
    ASSERT_EQ(mix.len(), 4);
    ASSERT_EQ(mix.sub(0).asInt(), 1);
    ASSERT_STREQ(mix.sub(1).asStr().c_str(), "two");
    ASSERT_TRUE(mix.sub(2).asBool());
    ASSERT_TRUE(mix.sub(3).cast<strStela>() == nullptr);
}

TEST_F(arrStelaTest, writeEmitsInlineBraces) {
    tstr<stela> root = stelaParser().parse("deps := {1, 2, 3}\n");
    ASSERT_TRUE(root);

    std::string written = stelaWriter().write(*root);
    ASSERT_STREQ(written.c_str(), "deps := {1, 2, 3}\n");
}

TEST_F(arrStelaTest, writeQuotesStringElements) {
    tstr<stela> root = stelaParser().parse("names := {\"a\", \"b\"}\n");
    ASSERT_TRUE(root);

    ASSERT_STREQ(stelaWriter().write(*root).c_str(), "names := {\"a\", \"b\"}\n");
}

TEST_F(arrStelaTest, nestedArraysStayInline) {
    tstr<stela> root = stelaParser().parse("grid := {{1, 2}, {3, 4}, {}}\n");
    ASSERT_TRUE(root);

    stela& grid = root->sub("grid");
    ASSERT_EQ(grid.len(), 3);
    ASSERT_EQ(grid.sub(0).len(), 2);
    ASSERT_EQ(grid.sub(1).sub(0).asInt(), 3);
    ASSERT_EQ(grid.sub(2).len(), 0);

    ASSERT_STREQ(stelaWriter().write(*root).c_str(), "grid := {{1, 2}, {3, 4}, {}}\n");
}

TEST_F(arrStelaTest, canonicalFixedPointWithArrays) {
    const std::string script = R"SRC(
def pkg
    name := "stela"
    deps := {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}
    tags := {"a", "b"}
    )SRC";

    tstr<stela> root1 = stelaParser().parse(script);
    ASSERT_TRUE(root1);

    std::string write1 = stelaWriter().write(*root1);
    tstr<stela> root2 = stelaParser().parse(write1);
    ASSERT_TRUE(root2);

    ASSERT_EQ(write1, stelaWriter().write(*root2));
    ASSERT_EQ(root2->sub("pkg").sub("deps").len(), 11);
    ASSERT_EQ(root2->sub("pkg").sub("deps").sub(10).asInt(), 11);
}

TEST_F(arrStelaTest, emptyArrayRoundTrips) {
    tstr<stela> root = stelaParser().parse("none := {}\n");
    ASSERT_TRUE(root);

    stela& none = root->sub("none");
    ASSERT_TRUE(none.cast<arrStela>() != nullptr);
    ASSERT_EQ(none.len(), 0);
    ASSERT_STREQ(stelaWriter().write(*root).c_str(), "none := {}\n");
}

TEST_F(arrStelaTest, missingChildDoesNotInsertPhantom) {
    // stela::sub(name) used to go through map::operator[], inserting a blank child.
    tstr<stela> root = stelaParser().parse("real := 1\n");
    ASSERT_TRUE(root);

    ASSERT_EQ(root->len(), 1);
    ASSERT_FALSE(root->sub("nope").isExist());
    ASSERT_FALSE(root->has("nope"));
    ASSERT_EQ(root->len(), 1);
}

TEST_F(arrStelaTest, trailingCommaLetsTheBraceCloseOnItsOwnLine) {
    tstr<stela> root = stelaParser().parse(R"SRC(
def pkg
    deps := {
        1,
        2,
    }
    name := "stela"
)SRC");
    ASSERT_TRUE(root);

    stela& pkg = root->sub("pkg");
    ASSERT_EQ(pkg.sub("deps").len(), 2);
    ASSERT_EQ(pkg.sub("deps").sub(1).asInt(), 2);
    ASSERT_STREQ(pkg.sub("name").asStr().c_str(), "stela");
}

TEST_F(arrStelaTest, trailingCommaOnOneLine) {
    tstr<stela> root = stelaParser().parse("deps := {1, 2,}\n");
    ASSERT_TRUE(root);
    ASSERT_EQ(root->sub("deps").len(), 2);
    ASSERT_STREQ(stelaWriter().write(*root).c_str(), "deps := {1, 2}\n");
}

TEST_F(arrStelaTest, loneCommaIsNotAnArray) {
    enablesZone logs(false);
    ASSERT_FALSE(stelaParser().parse("deps := {,}\n"));
}

TEST_F(arrStelaTest, anonymousDefsMakeAListOfObjects) {
    tstr<stela> root = stelaParser().parse(R"SRC(
platforms := {
    def: arch := "x64", os := "linux",
    def: arch := "arm64", os := "macos",
}
name := "byeol"
)SRC");
    ASSERT_TRUE(root);

    stela& platforms = root->sub("platforms");
    ASSERT_EQ(platforms.len(), 2);
    ASSERT_EQ(platforms.sub(0).len(), 2);
    ASSERT_STREQ(platforms.sub(0).sub("os").asStr().c_str(), "linux");
    ASSERT_STREQ(platforms.sub(1).sub("arch").asStr().c_str(), "arm64");
    ASSERT_STREQ(root->sub("name").asStr().c_str(), "byeol");
}

TEST_F(arrStelaTest, anonymousDefsNestThroughArrays) {
    tstr<stela> root = stelaParser().parse(R"SRC(
toolchains := {
    def: ver := 0.2.13, platforms := {
        def: arch := "x64", os := "linux",
        def: arch := "arm64", os := "macos",
    },
    def: ver := 0.2.14, platforms := {},
}
)SRC");
    ASSERT_TRUE(root);

    stela& toolchains = root->sub("toolchains");
    ASSERT_EQ(toolchains.len(), 2);
    const verStela& ver = toolchains.sub(0).sub("ver").cast<verStela>() OR_ASSERT(ver);
    ASSERT_TRUE(ver == verStela(0, 2, 13));
    ASSERT_STREQ(toolchains.sub(0).sub("platforms").sub(1).sub("os").asStr().c_str(), "macos");
    ASSERT_EQ(toolchains.sub(1).sub("platforms").len(), 0);
}

TEST_F(arrStelaTest, emptyAnonymousDef) {
    tstr<stela> root = stelaParser().parse("objs := {def:, def: a := 1}\n");
    ASSERT_TRUE(root);

    ASSERT_EQ(root->sub("objs").len(), 2);
    ASSERT_EQ(root->sub("objs").sub(0).len(), 0);
    ASSERT_EQ(root->sub("objs").sub(1).sub("a").asInt(), 1);
}

TEST_F(arrStelaTest, anonymousDefIsOnlyAnArrayElement) {
    enablesZone logs(false);
    // a field with no `def:` to belong to.
    ASSERT_FALSE(stelaParser().parse("objs := {1, a := 2}\n"));
    ASSERT_FALSE(stelaParser().parse("objs := {{1}, a := 2}\n"));
    // a named def has nothing to be found by inside an array, and vice versa.
    ASSERT_FALSE(stelaParser().parse("objs := {def p: a := 1}\n"));
    ASSERT_FALSE(stelaParser().parse("def: a := 1\n"));
    ASSERT_FALSE(stelaParser().parse("objs := {def: a := 1; b := 2}\n"));
}

TEST_F(arrStelaTest, namedDefInsideAnonymousDefTakesTheFieldsAfterIt) {
    tstr<stela> root = stelaParser().parse("objs := {def: a := 1, def inner: y := 2, z := 3, def: b := 4, 5}\n");
    ASSERT_TRUE(root);

    stela& objs = root->sub("objs");
    ASSERT_EQ(objs.len(), 3);
    stela& first = objs.sub(0);
    ASSERT_EQ(first.len(), 2);
    ASSERT_EQ(first.sub("a").asInt(), 1);
    // the nearest def gets `z`, as an else goes to the nearest if.
    stela& inner = first.sub("inner");
    ASSERT_TRUE(inner.cast<defStela>());
    ASSERT_EQ(inner.len(), 2);
    ASSERT_EQ(inner.sub("z").asInt(), 3);
    ASSERT_EQ(objs.sub(1).sub("b").asInt(), 4);
    ASSERT_EQ(objs.sub(2).asInt(), 5);
}

TEST_F(arrStelaTest, namedDefInsideAnonymousDefMatchesTheOneLineDef) {
    // the same rule a one-line def outside an array already has.
    tstr<stela> root = stelaParser().parse("def pos: x := 1, def inner: y := 2, z := 3\n");
    ASSERT_TRUE(root);
    ASSERT_EQ(root->sub("pos").sub("inner").sub("z").asInt(), 3);

    root = stelaParser().parse("objs := {def: def a: def b: x := 1, y := 2, def c:}\n");
    ASSERT_TRUE(root);
    stela& b = root->sub("objs").sub(0).sub("a").sub("b");
    ASSERT_EQ(b.len(), 3);
    ASSERT_EQ(b.sub("y").asInt(), 2);
    ASSERT_TRUE(b.sub("c").cast<defStela>());
    ASSERT_EQ(b.sub("c").len(), 0);
}

TEST_F(arrStelaTest, fieldAfterAnArrayValueStaysInItsDef) {
    // an array closes with its brace, so only a def can be the nearest one.
    tstr<stela> root = stelaParser().parse("objs := {def: c := {def: e := 3}, f := 4}\n");
    ASSERT_TRUE(root);
    stela& first = root->sub("objs").sub(0);
    ASSERT_EQ(first.sub("f").asInt(), 4);
    ASSERT_EQ(first.sub("c").sub(0).len(), 1);
}

TEST_F(arrStelaTest, namedDefInArrayNeedsAnAnonymousDef) {
    enablesZone logs(false);
    ASSERT_FALSE(stelaParser().parse("objs := {5, def p: a := 1}\n"));
    ASSERT_FALSE(stelaParser().parse("objs := {def: a := 1, def p}\n"));
}

TEST_F(arrStelaTest, writeNamedDefInsideAnonymousDef) {
    const std::string script = "objs := {def: a := 1, def inner: y := 2, z := 3, def: def e:, def: b := 4}\n";
    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);
    ASSERT_EQ(stelaWriter().write(*root), script);
}

TEST_F(arrStelaTest, blockDefsMakeElements) {
    // a newline and indentation in place of the colon, as for any def.
    tstr<stela> root = stelaParser().parse(R"SRC(objs := {
    def
        a := 1
        def inner
            y := 2
        z := 3
    def
        b := 2
}
)SRC");
    ASSERT_TRUE(root);

    stela& objs = root->sub("objs");
    ASSERT_EQ(objs.len(), 2);
    // the indentation tells where `z` belongs, which one line cannot.
    stela& first = objs.sub(0);
    ASSERT_EQ(first.len(), 3);
    ASSERT_EQ(first.sub("inner").len(), 1);
    ASSERT_EQ(first.sub("z").asInt(), 3);
    ASSERT_EQ(objs.sub(1).sub("b").asInt(), 2);
}

TEST_F(arrStelaTest, blockDefsInsideAnIndentedDef) {
    tstr<stela> root = stelaParser().parse(R"SRC(def pack
    objs := {
        def
            a := 1
        def
            b := 2
    }
    after := 3
)SRC");
    ASSERT_TRUE(root);

    stela& pack = root->sub("pack");
    ASSERT_EQ(pack.sub("objs").len(), 2);
    ASSERT_EQ(pack.sub("after").asInt(), 3);
}

TEST_F(arrStelaTest, blockDefsMixWithOtherElements) {
    // a block ends its element as a comma does: what follows needs none.
    tstr<stela> root = stelaParser().parse(R"SRC(objs := {
    def
        a := 1
    5,
    def: b := 2,
    def
        c := 3
    7,
}
)SRC");
    ASSERT_TRUE(root);

    stela& objs = root->sub("objs");
    ASSERT_EQ(objs.len(), 5);
    ASSERT_EQ(objs.sub(1).asInt(), 5);
    ASSERT_EQ(objs.sub(2).sub("b").asInt(), 2);
    ASSERT_EQ(objs.sub(3).sub("c").asInt(), 3);
    ASSERT_EQ(objs.sub(4).asInt(), 7);
}

TEST_F(arrStelaTest, blockDefTakesNoFieldAfterIt) {
    enablesZone logs(false);
    // the block is closed: a field after it has no `def:` to join.
    ASSERT_FALSE(stelaParser().parse("objs := {\n    def\n        a := 1\n    , x := 1\n}\n"));
    ASSERT_FALSE(stelaParser().parse("objs := {def\n    a := 1\n, x := 1}\n"));
}

TEST_F(arrStelaTest, writeBlockDefsWhereOneLineCannotHoldThem) {
    const std::string script = R"SRC(toolchains := {
    def
        ver := 0.2.13.0
        def x64_linux
            url := "a"
        def arm64_macos
            url := "b"
    5,
    def: ver := 0.2.12.0, def x64_linux: url := "c",
    {
        def
            x := 1
            def p:
            y := 2
    },
}
schemaVer := 1
)SRC";
    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);
    stela& first = root->sub("toolchains").sub(0);
    ASSERT_EQ(first.sub("arm64_macos").sub("url").asStr(), "b");
    ASSERT_EQ(root->sub("toolchains").sub(3).sub(0).sub("y").asInt(), 2);

    std::string written = stelaWriter().write(*root);
    ASSERT_EQ(written, script);
}

TEST_F(arrStelaTest, writeOneLineDefsStayOnOneLine) {
    // a def nested last is still one line: only what would be read back differently goes to blocks.
    tstr<stela> root =
        stelaParser().parse("objs := {\n    def\n        a := 1\n        def p\n            q := 2\n}\n");
    ASSERT_TRUE(root);
    ASSERT_EQ(stelaWriter().write(*root), "objs := {def: a := 1, def p: q := 2}\n");
}

TEST_F(arrStelaTest, writeAnonymousDefsInline) {
    const std::string script = "objs := {def: a := 1, b := \"x\", def:, def: c := {1, 2}, d := {def: e := 3}}\n";
    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    std::string written = stelaWriter().write(*root);
    ASSERT_EQ(written, script);

    tstr<stela> reparsed = stelaParser().parse(written);
    ASSERT_TRUE(reparsed);
    ASSERT_EQ(stelaWriter().write(*reparsed), written);
}

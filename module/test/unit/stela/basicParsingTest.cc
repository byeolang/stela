#include "test/byeolTest.hpp"
#include "clog/enablesZone.hpp"

using namespace by;
using namespace std;

struct basicParsing: public byeolTest {};

TEST_F(basicParsing, testScript) {
    const std::string script = R"SRC(
        def programmer
           say := "html is not a programming language!"
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& programmer = root->sub("programmer");
    ASSERT_TRUE(programmer.isExist());

    stela& say = programmer["say"];
    ASSERT_TRUE(say.isExist());

    ASSERT_STREQ(say.asStr().c_str(), "html is not a programming language!");
}

TEST_F(basicParsing, testScriptEndsWithEOF) {
    const std::string script = R"SRC(
        def programmer
           say := "html is not a programming language!"
           age := 12)SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& programmer = root->sub("programmer");
    ASSERT_TRUE(programmer.isExist());

    stela& say = programmer["say"];
    ASSERT_TRUE(say.isExist());
    ASSERT_STREQ(say.asStr().c_str(), "html is not a programming language!");

    stela& age = programmer["age"];
    ASSERT_TRUE(age.isExist());
    ASSERT_EQ(age.asInt(), 12);
}

TEST_F(basicParsing, testScriptWithPodScope) {
    const std::string script = R"SRC(
        say := "html is not a programming language!"
        age := 12
        def ramen
            name := "doshirak"
    )SRC";

    tstr<stela> file = stelaParser().parse(script);
    ASSERT_TRUE(file);

    stela& say = file->sub("say");
    ASSERT_TRUE(say.isExist());
    ASSERT_STREQ(say.asStr().c_str(), "html is not a programming language!");

    stela& ramen = file->sub("ramen");
    ASSERT_TRUE(ramen.isExist());
    {
        stela& name = ramen["name"];
        ASSERT_TRUE(name.isExist());
        ASSERT_STREQ(name.asStr().c_str(), "doshirak");
    }
}

TEST_F(basicParsing, testNullObjNegative) {
    const std::string script = R"SRC(
        say := "html is not a programming language!"
        age := 12
        def ramen
            name := "doshirak"
    )SRC";

    tstr<stela> file = stelaParser().parse(script);
    ASSERT_TRUE(file);

    stela& notExist = file->sub("dogecoin");
    ASSERT_FALSE(notExist);
    ASSERT_STREQ(notExist.asStr().c_str(), "");
    ASSERT_EQ(notExist.asInt(), 0);
    ASSERT_EQ(notExist.asBool(), false);
    ASSERT_EQ(notExist.asChar(), '\0');
}

TEST_F(basicParsing, testVerObject) {
    const std::string script = R"SRC(
        def man
            dummy := 5
            name := "dark souls"
            ver := 1.0.8
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& man = root->sub("man");
    stela& name = man["name"];
    ASSERT_TRUE(name);

    ASSERT_STREQ(name.asStr().c_str(), "dark souls");

    verStela& ver = man["ver"].cast<verStela>() OR_ASSERT(ver);
    ASSERT_STREQ(ver.asStr().c_str(), "1.0.8.0"); // patch version set to default 0.
    ASSERT_EQ(ver.asMajor(), 1);
    ASSERT_EQ(ver.asMinor(), 0);
    ASSERT_EQ(ver.asPatch(), 8);

    ASSERT_TRUE(ver >= verStela(1, 0, 7));
    ASSERT_TRUE(ver >= verStela(1, 0, 8));
    ASSERT_TRUE(ver == verStela(1, 0, 8));
    ASSERT_FALSE(ver < verStela(1, 0, 8));
    ASSERT_TRUE(ver < verStela(1, 1, 8));
    ASSERT_FALSE(ver < verStela(0, 2, 8));
    ASSERT_TRUE(ver > verStela(0, 2, 8));
}

TEST_F(basicParsing, testNullThisTest) {
    const std::string script = R"SRC(
        def empty
            name := "wow"
    )SRC";

    tstr<stela> file = stelaParser().parse(script);
    ASSERT_TRUE(file);

    stela& name = file->sub("empty")["name"];
    ASSERT_TRUE(name);
    stela& shouldNotExist = name["food"]["noodle"]["Jajangmyeon"];
    ASSERT_FALSE(shouldNotExist);
}

TEST_F(basicParsing, testIteration) {
    const std::string script = R"SRC(
        def person
            name := "gorden freeman"
            lookingFor := "crowbar"
            whenWillThereBeAHalflife := 3
    )SRC";

    tstr<stela> file = stelaParser().parse(script);
    ASSERT_TRUE(file);

    map<string, string> expects;
    expects.insert(make_pair("name", "gorden freeman"));
    expects.insert(make_pair("lookingFor", "crowbar"));
    expects.insert(make_pair("whenWillThereBeAHalflife", "3"));

    stela& person = file->sub("person");
    ASSERT_EQ(expects.size(), person.len());

    for(const auto& e: person) {
        const string& name = e->getName();

        ASSERT_STREQ(e->asStr().c_str(), expects[name].c_str());
    }
}

TEST_F(basicParsing, testNullThisAccess) {
    const std::string script = R"SRC(
        def empty
            name := "wow"
    )SRC";

    tstr<stela> file = stelaParser().parse(script);
    ASSERT_TRUE(file);

    string shouldExist = file->sub("null obj")["and so null"].asStr();
    ASSERT_STREQ(shouldExist.c_str(), "");
}

TEST_F(basicParsing, testManifestScript) {
    const std::string script = R"SRC(
        def entrypoints
            def cpp
                path := "./libsamplePod.pod"
                name := "samplePod"
        ver := 2.1.0
        author := "kniz"
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    verStela& rootVer = root->sub("ver").cast<verStela>() OR_ASSERT(rootVer);
    ASSERT_TRUE(rootVer < verStela(2, 1, 1));
    ASSERT_STREQ(root->sub("author").asStr().c_str(), "kniz");

    stela& entrys = root->sub("entrypoints");
    ASSERT_TRUE(entrys);

    ASSERT_EQ(entrys.len(), 1);
    ASSERT_STREQ(entrys["cpp"]["path"].asStr().c_str(), "./libsamplePod.pod");
}

TEST_F(basicParsing, testValStelaConstructors) {
    boolStela boolVal(true, "flag");
    ASSERT_STREQ(boolVal.asStr().c_str(), "true");
    ASSERT_TRUE(boolVal.asBool());

    boolStela boolFalse(false, "disabled");
    ASSERT_STREQ(boolFalse.asStr().c_str(), "false");
    ASSERT_FALSE(boolFalse.asBool());

    numStela intVal(42, "number");
    ASSERT_EQ(intVal.asInt(), 42);
    ASSERT_STREQ(intVal.asStr().c_str(), "42");

    numStela floatVal(3.14f, "pi");
    ASSERT_STREQ(floatVal.asStr().substr(0, 4).c_str(), "3.14");
}

TEST_F(basicParsing, testValStelaAsChar) {
    const std::string script = R"SRC(
        letter := "A"
        empty := ""
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& letter = root->sub("letter");
    ASSERT_EQ(letter.asChar(), 'A');

    stela& empty = root->sub("empty");
    ASSERT_EQ(empty.asChar(), '\0');
}

TEST_F(basicParsing, testValStelaAsBool) {
    const std::string script = R"SRC(
        t1 := "true"
        f1 := "false"
        t2 := "TRUE"
        f2 := "FALSE"
        nz := "5"
        z := "0"
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    ASSERT_TRUE(root->sub("t1").asBool());
    ASSERT_FALSE(root->sub("f1").asBool());
    ASSERT_TRUE(root->sub("t2").asBool());
    ASSERT_FALSE(root->sub("f2").asBool());
    ASSERT_TRUE(root->sub("nz").asBool());
    ASSERT_FALSE(root->sub("z").asBool());
}

TEST_F(basicParsing, testStelaDelMethod) {
    const std::string script = R"SRC(
        name := "test"
        age := 25
        city := "seoul"
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);
    ASSERT_EQ(root->len(), 3);

    root->del("age");
    ASSERT_EQ(root->len(), 2);
    ASSERT_FALSE(root->has("age"));
    ASSERT_TRUE(root->has("name"));

    stela& cityRef = root->sub("city");
    root->del(cityRef);
    ASSERT_EQ(root->len(), 1);
    ASSERT_FALSE(root->has("city"));

    root->del((const nchar*) "name");
    ASSERT_EQ(root->len(), 0);
}

TEST_F(basicParsing, testStelaSetName) {
    defStela node("original");
    ASSERT_STREQ(node.getName().c_str(), "original");

    node.setName("renamed");
    ASSERT_STREQ(node.getName().c_str(), "renamed");

    node.setName((const nchar*) "cstring");
    ASSERT_STREQ(node.getName().c_str(), "cstring");

    node.setName((const nchar*) nullptr);
    ASSERT_STREQ(node.getName().c_str(), "cstring");
}

TEST_F(basicParsing, testStelaIndexAccess) {
    const std::string script = R"SRC(
        first := "a"
        second := "b"
        third := "c"
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& elem0 = root->sub(0);
    ASSERT_TRUE(elem0);

    stela& elem1 = root->sub(1);
    ASSERT_TRUE(elem1);

    stela& elem2 = root->sub(2);
    ASSERT_TRUE(elem2);

    stela& outOfBounds = root->sub(10);
    ASSERT_FALSE(outOfBounds);

    stela& negative = root->sub(-1);
    ASSERT_FALSE(negative);
}

TEST_F(basicParsing, testStelaCStringOperator) {
    const std::string script = R"SRC(
        def config
            host := "localhost"
            port := 8080
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& config = (*root)[(const nchar*) "config"];
    ASSERT_TRUE(config);

    stela& host = config[(const nchar*) "host"];
    ASSERT_STREQ(host.asStr().c_str(), "localhost");

    stela& notExist = config[(const nchar*) nullptr];
    ASSERT_FALSE(notExist);
}

TEST_F(basicParsing, testStelaDefaultValues) {
    defStela emptyNode("empty");

    ASSERT_EQ(emptyNode.asInt(), 0);
    ASSERT_EQ(emptyNode.asChar(), '\0');
    ASSERT_STREQ(emptyNode.asStr().c_str(), "");
    ASSERT_FALSE(emptyNode.asBool());
    ASSERT_TRUE(emptyNode.isExist());
}

TEST_F(basicParsing, testComplexNestedScript) {
    const std::string script = R"SRC(
        def database
            def connection
                host := "localhost"
                port := 5432
                timeout := 30
            def credentials
                user := "admin"
                password := "secret"
        def logging
            level := "info"
            enabled := true
    )SRC";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& db = root->sub("database");
    ASSERT_TRUE(db);

    stela& conn = db["connection"];
    ASSERT_EQ(conn["port"].asInt(), 5432);
    ASSERT_EQ(conn["timeout"].asInt(), 30);

    stela& creds = db["credentials"];
    ASSERT_STREQ(creds["user"].asStr().c_str(), "admin");

    stela& log = root->sub("logging");
    ASSERT_TRUE(log["enabled"].asBool());
}

TEST_F(basicParsing, testCRLFScript) {
    // no file is involved here, so no text mode translation hides the CR. this is the
    // shape a manifest fetched straight from the network arrives in.
    tstr<stela> root = stelaParser().parse("a := 1\r\nb := 2\r\n");
    ASSERT_TRUE(root);

    ASSERT_EQ(root->sub("a").asInt(), 1);
    ASSERT_EQ(root->sub("b").asInt(), 2);
}

TEST_F(basicParsing, testCRLFScriptWithIndent) {
    const std::string script =
        "def database\r\n"
        "    host := \"localhost\"\r\n"
        "    port := 5432\r\n";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& db = root->sub("database");
    ASSERT_TRUE(db.isExist());
    ASSERT_STREQ(db["host"].asStr().c_str(), "localhost");
    ASSERT_EQ(db["port"].asInt(), 5432);
}

TEST_F(basicParsing, testCRLFScriptKeepsColumn) {
    // dropping the CR must not shift the columns the offside rule counts, so a dedent
    // still lands where it did with LF.
    const std::string script =
        "def outer\r\n"
        "    def inner\r\n"
        "        deep := 1\r\n"
        "    shallow := 2\r\n";

    tstr<stela> root = stelaParser().parse(script);
    ASSERT_TRUE(root);

    stela& outer = root->sub("outer");
    ASSERT_TRUE(outer.isExist());
    ASSERT_EQ(outer["inner"]["deep"].asInt(), 1);
    ASSERT_EQ(outer["shallow"].asInt(), 2);
}

TEST_F(basicParsing, testBareCRIsStillUnexpected) {
    // a CR in the middle of a line is not a line ending. it should still be reported
    // rather than silently swallowed.
    ASSERT_FALSE(stelaParser().parse("a := \r1\n"));
}

TEST_F(basicParsing, testIntLiteralOutOfRangeIsAnError) {
    // std::stoi threw on a literal wider than nint and the exception escaped parse(),
    // taking the process with it. it should be an ordinary parse error now.
    ASSERT_FALSE(stelaParser().parse("size := 3000000000\n"));
}

TEST_F(basicParsing, testHexLiteralOutOfRangeIsAnError) { ASSERT_FALSE(stelaParser().parse("mask := 0xFFFFFFFFFF\n")); }

TEST_F(basicParsing, testIntLiteralAtTheBoundaryStillParses) {
    tstr<stela> root = stelaParser().parse("size := 2147483647\n");
    ASSERT_TRUE(root);
    ASSERT_EQ(root->sub("size").asInt(), 2147483647);
}

TEST_F(basicParsing, testOutOfRangeValueReadsAsZero) {
    // a node built directly, bypassing the scanner: asInt() must not throw either.
    numStela big("3000000000", "big");
    ASSERT_EQ(big.asInt(), 0);
    ASSERT_FALSE(big.asBool());
    ASSERT_STREQ(big.asStr().c_str(), "3000000000");
}

TEST_F(basicParsing, testNonNumericValueReadsAsZero) {
    numStela word("hello", "word");
    ASSERT_EQ(word.asInt(), 0);
}

TEST_F(basicParsing, testOneLineDefSeparatesWithComma) {
    tstr<stela> root = stelaParser().parse("def p: arch := \"x64\", os := \"linux\"\nb := 1\n");
    ASSERT_TRUE(root);

    stela& p = root->sub("p");
    ASSERT_EQ(p.len(), 2);
    ASSERT_STREQ(p.sub("arch").asStr().c_str(), "x64");
    ASSERT_STREQ(p.sub("os").asStr().c_str(), "linux");
    ASSERT_EQ(root->sub("b").asInt(), 1);
}

TEST_F(basicParsing, testOneLineDefEndsWithNestedDef) {
    tstr<stela> root = stelaParser().parse("def p: a := 1, def q: b := 2\n");
    ASSERT_TRUE(root);

    ASSERT_EQ(root->sub("p").sub("a").asInt(), 1);
    ASSERT_EQ(root->sub("p").sub("q").sub("b").asInt(), 2);
}

TEST_F(basicParsing, testOneLineDefRejectsSemicolon) {
    enablesZone logs(false);
    ASSERT_FALSE(stelaParser().parse("def p: a := 1; b := 2\n"));
}

TEST_F(basicParsing, testEmptyOneLineDef) {
    tstr<stela> root = stelaParser().parse("def p:\nb := 1\n");
    ASSERT_TRUE(root);

    ASSERT_TRUE(root->sub("p").isExist());
    ASSERT_EQ(root->sub("p").len(), 0);
    ASSERT_EQ(root->sub("b").asInt(), 1);
}

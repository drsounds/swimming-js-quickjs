// Conformance checks every JavaScript engine backend has to pass.
#include <cstdio>
#include <cstdlib>
#include <string>

#include <swimming/js/quickjs.hpp>

#define CHECK(condition)                                                             \
    do {                                                                             \
        if (!(condition)) {                                                          \
            std::fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
            std::exit(1);                                                            \
        }                                                                            \
    } while (0)

using namespace swimming::js;

int main() {
    auto engine = createQuickJsEngine();
    std::string seen;
    engine->registerObject("N", {{"echo", [&](const std::vector<JsValue>& args) {
                                      seen = args.at(0).string();
                                      return JsValue(7.0);
                                  }}});

    // Values round-trip through native functions.
    engine->eval("var id = N.echo('h\\u00e9llo'); if (id !== 7) throw new Error('ids must be numbers');");
    CHECK(seen == "h\xC3\xA9llo");

    // Promise jobs only run when drained.
    engine->eval("var resolved = false; Promise.resolve().then(function () { resolved = true; });");
    engine->eval("function isResolved() { return resolved; }");
    CHECK(!engine->callGlobal("isResolved", {})->isTrue());
    engine->runJobs();
    CHECK(engine->callGlobal("isResolved", {})->isTrue());

    // Exceptions surface with their message.
    bool threw = false;
    try {
        engine->eval("throw new TypeError('boom')");
    } catch (const JsError& error) {
        threw = std::string(error.what()).find("boom") != std::string::npos;
    }
    CHECK(threw);

    // Missing hooks are not an error.
    CHECK(!engine->callGlobal("nothing", {JsValue(1.0)}));
    std::puts("swimming-js-quickjs: ok");
    return 0;
}

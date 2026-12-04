#include <swimming/js/quickjs.hpp>

#include <exception>

#include <quickjs.h>

namespace swimming::js {
namespace {

class QuickJsEngine final : public JsEngine {
public:
    QuickJsEngine() {
        runtime_ = JS_NewRuntime();
        if (!runtime_) throw JsError("cannot create a QuickJS runtime");
        context_ = JS_NewContext(runtime_);
        if (!context_) {
            JS_FreeRuntime(runtime_);
            throw JsError("cannot create a QuickJS context");
        }
        JS_SetContextOpaque(context_, this);
    }

    ~QuickJsEngine() override {
        JS_FreeContext(context_);
        JS_FreeRuntime(runtime_);
    }

    QuickJsEngine(const QuickJsEngine&) = delete;
    QuickJsEngine& operator=(const QuickJsEngine&) = delete;

    const char* name() const override { return "QuickJS"; }

    void registerObject(const std::string& name, Functions functions) override {
        JSValue object = JS_NewObject(context_);
        if (JS_IsException(object)) throw describe();
        for (auto& [key, function] : functions) {
            const int index = static_cast<int>(natives_.size());
            natives_.push_back(std::make_unique<NativeFunction>(std::move(function)));
            JSValue data = JS_NewInt32(context_, index);
            JSValue wrapped = JS_NewCFunctionData(context_, &QuickJsEngine::call, 0, 0, 1, &data);
            JS_FreeValue(context_, data);
            if (JS_IsException(wrapped) || JS_SetPropertyStr(context_, object, key.c_str(), wrapped) < 0) {
                JS_FreeValue(context_, object);
                throw describe();
            }
        }
        JSValue global = JS_GetGlobalObject(context_);
        const int status = JS_SetPropertyStr(context_, global, name.c_str(), object);  // takes `object`
        JS_FreeValue(context_, global);
        if (status < 0) throw describe();
    }

    void eval(const std::string& source) override {
        JS_UpdateStackTop(runtime_);
        JSValue result = JS_Eval(context_, source.c_str(), source.size(), "<eval>", JS_EVAL_TYPE_GLOBAL);
        if (JS_IsException(result)) throw describe();
        JS_FreeValue(context_, result);
    }

    std::optional<JsValue> callGlobal(const std::string& name, const std::vector<JsValue>& args) override {
        JS_UpdateStackTop(runtime_);
        JSValue global = JS_GetGlobalObject(context_);
        JSValue function = JS_GetPropertyStr(context_, global, name.c_str());
        JS_FreeValue(context_, global);
        if (JS_IsException(function)) throw describe();
        if (!JS_IsFunction(context_, function)) {
            JS_FreeValue(context_, function);
            return std::nullopt;
        }
        std::vector<JSValue> values;
        values.reserve(args.size());
        for (const JsValue& arg : args) values.push_back(toJs(context_, arg));
        JSValue result = JS_Call(context_, function, JS_UNDEFINED, static_cast<int>(values.size()), values.data());
        for (JSValue& value : values) JS_FreeValue(context_, value);
        JS_FreeValue(context_, function);
        if (JS_IsException(result)) throw describe();
        JsValue out = fromJs(context_, result);
        JS_FreeValue(context_, result);
        return out;
    }

    void runJobs() override {
        JS_UpdateStackTop(runtime_);
        JSContext* context = nullptr;
        int status;
        while ((status = JS_ExecutePendingJob(runtime_, &context)) > 0) {}
        if (status < 0) JS_FreeValue(context, JS_GetException(context));
    }

private:
    static JsValue fromJs(JSContext* context, JSValueConst value) {
        if (JS_IsBool(value)) return JsValue(JS_ToBool(context, value) > 0);
        if (JS_IsNumber(value)) {
            double number = 0;
            if (JS_ToFloat64(context, &number, value) < 0) return JsValue();
            return JsValue(number);
        }
        if (JS_IsString(value)) {
            std::size_t size = 0;
            const char* text = JS_ToCStringLen(context, &size, value);
            if (!text) return JsValue();
            JsValue out{std::string(text, size)};
            JS_FreeCString(context, text);
            return out;
        }
        return JsValue();
    }

    static JSValue toJs(JSContext* context, const JsValue& value) {
        if (const bool* b = value.asBool()) return JS_NewBool(context, *b);
        if (const double* n = value.asNumber()) return JS_NewFloat64(context, *n);
        if (const std::string* s = value.asString()) return JS_NewStringLen(context, s->data(), s->size());
        return JS_UNDEFINED;
    }

    /// Trampoline for every native function; `data` holds its index.
    static JSValue call(JSContext* context, JSValueConst, int argc, JSValueConst* argv, int, JSValueConst* data) {
        auto* self = static_cast<QuickJsEngine*>(JS_GetContextOpaque(context));
        int32_t index = -1;
        if (JS_ToInt32(context, &index, data[0]) < 0) return JS_EXCEPTION;
        try {
            std::vector<JsValue> args;
            args.reserve(static_cast<std::size_t>(argc));
            for (int i = 0; i < argc; ++i) args.push_back(fromJs(context, argv[i]));
            return toJs(context, (*self->natives_.at(static_cast<std::size_t>(index)))(args));
        } catch (const std::exception& error) {  // must not unwind through C frames
            return JS_ThrowInternalError(context, "%s", error.what());
        }
    }

    std::string text(JSValueConst value) {
        const char* raw = JS_ToCString(context_, value);
        if (!raw) {
            JS_FreeValue(context_, JS_GetException(context_));
            return {};
        }
        std::string out(raw);
        JS_FreeCString(context_, raw);
        return out;
    }

    /// Takes the pending exception and renders it with its stack.
    JsError describe() {
        JSValue exception = JS_GetException(context_);
        std::string message = text(exception);
        if (JS_IsObject(exception)) {
            JSValue stack = JS_GetPropertyStr(context_, exception, "stack");
            if (JS_IsString(stack)) message += "\n" + text(stack);
            JS_FreeValue(context_, stack);
        }
        JS_FreeValue(context_, exception);
        return JsError(message.empty() ? "unknown JavaScript error" : message);
    }

    JSRuntime* runtime_ = nullptr;
    JSContext* context_ = nullptr;
    std::vector<std::unique_ptr<NativeFunction>> natives_;
};

}  // namespace

std::unique_ptr<JsEngine> createQuickJsEngine() { return std::make_unique<QuickJsEngine>(); }

}  // namespace swimming::js

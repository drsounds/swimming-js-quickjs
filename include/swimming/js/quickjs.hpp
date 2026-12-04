#pragma once
// QuickJS (quickjs-ng) backend for swimming-js.
#include <memory>

#include <swimming/js/engine.hpp>

namespace swimming::js {

std::unique_ptr<JsEngine> createQuickJsEngine();

}  // namespace swimming::js

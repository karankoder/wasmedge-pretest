#include <cstdio>
#include <cstdlib>
#include <wasmedge/wasmedge.h>

#define CHECK_RESULT(res, msg, cleanup) do { \
  if (!WasmEdge_ResultOK(res)) { \
    fprintf(stderr, "%s: %s\n", msg, WasmEdge_ResultGetMessage(res)); \
    cleanup; \
    return EXIT_FAILURE; \
  } \
} while(0)

class WasmEdgeContext {
public:
  WasmEdge_VMContext *vm = nullptr;
  WasmEdge_String mod_name;
  WasmEdge_String func_name;
  bool mod_name_created = false;
  bool func_name_created = false;

  WasmEdgeContext() {
    vm = WasmEdge_VMCreate(nullptr, nullptr);
  }

  ~WasmEdgeContext() {
    if (func_name_created) WasmEdge_StringDelete(func_name);
    if (mod_name_created) WasmEdge_StringDelete(mod_name);
    if (vm) WasmEdge_VMDelete(vm);
  }

  bool is_valid() const { return vm != nullptr; }

  void create_strings() {
    mod_name = WasmEdge_StringCreateByCString("lib");
    func_name = WasmEdge_StringCreateByCString("add_and_square");
    mod_name_created = func_name_created = true;
  }
};

static bool get_user_input(int64_t *num1, int64_t *num2) {
  printf("Enter two numbers: ");
  return scanf("%ld %ld", num1, num2) == 2;
}

int main() {
  WasmEdgeContext ctx;
  if (!ctx.is_valid()) {
    fprintf(stderr, "Failed to create VM context.\n");
    return EXIT_FAILURE;
  }

  ctx.create_strings();
  
  WasmEdge_Result res = WasmEdge_VMRegisterModuleFromFile(ctx.vm, ctx.mod_name, "lib.wasm");
  CHECK_RESULT(res, "Failed to register lib.wasm", {});

  int64_t num1, num2;
  if (!get_user_input(&num1, &num2)) {
    fprintf(stderr, "Invalid input format. Please enter two integers.\n");
    return EXIT_FAILURE;
  }

  WasmEdge_Value params[] = {WasmEdge_ValueGenI64(num1), WasmEdge_ValueGenI64(num2)};
  WasmEdge_Value returns[1];

  res = WasmEdge_VMRunWasmFromFile(ctx.vm, "calc.wasm", ctx.func_name, params, 2, returns, 1);
  CHECK_RESULT(res, "Execution failed", {});

  int64_t result = WasmEdge_ValueGetI64(returns[0]);
  printf("add_and_square(%ld, %ld) = %ld\n", num1, num2, result);

  return EXIT_SUCCESS;
}

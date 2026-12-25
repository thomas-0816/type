#include "type_internal.h"
#include "zend_closures.h"

/* Function/method argument and return validation observer. */

/* -------------------------------------------------------------------------
 * Function / method observer
 * ------------------------------------------------------------------------- */

static inline int php_type_find_parameter_index(zend_function *func, zend_string *name)
{
    for (uint32_t i = 0; i < func->common.num_args; i++) {
        zend_arg_info *arg_info = &func->common.arg_info[i];
        if (arg_info->name && zend_string_equals(arg_info->name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static void php_type_throw_argument_error(
    zend_function *func,
    zend_string *function_name,
    uint32_t arg_index,
    php_type_compiled *compiled,
    const zval *value,
    php_validate_ctx *ctx)
{
    const char *leaf_name = ctx->has_leaf ? ctx->leaf_type : php_type_zval_value_name(value);
    const char *arg_name = "";
    if (arg_index < func->common.num_args && func->common.arg_info[arg_index].name) {
        arg_name = ZSTR_VAL(func->common.arg_info[arg_index].name);
    }

    if (ctx->has_leaf && ctx->path_len > 0) {
        zend_type_error(
            "%s(): Argument #%u ($%s) must be of type %s, %s given at %s",
            ZSTR_VAL(function_name),
            arg_index + 1,
            arg_name,
            ZSTR_VAL(compiled->expr),
            leaf_name,
            ctx->path);
    } else {
        zend_type_error(
            "%s(): Argument #%u ($%s) must be of type %s, %s given",
            ZSTR_VAL(function_name),
            arg_index + 1,
            arg_name,
            ZSTR_VAL(compiled->expr),
            leaf_name);
    }
}

static inline bool php_type_validate_argument_zval(
    zend_function *func,
    zend_execute_data *execute_data,
    zend_string *function_name,
    uint32_t arg_index,
    zend_string *expr,
    zend_class_entry *scope)
{
    php_type_compiled *compiled = php_type_get_compiled(expr);
    if (!compiled) {
        return false;
    }

    if (arg_index >= ZEND_CALL_NUM_ARGS(execute_data)) {
        return true;
    }

    zval *arg = ZEND_CALL_ARG(execute_data, arg_index + 1);
    if (Z_TYPE_P(arg) == IS_UNDEF) {
        return true;
    }

    php_validate_ctx ctx;
    if (php_type_validate_zval(compiled, arg, scope, &ctx)) {
        return true;
    }

    if (!EG(exception)) {
        php_type_throw_argument_error(func, function_name, arg_index, compiled, arg, &ctx);
    }
    return false;
}

static inline bool php_type_validate_argument_from_attr(
    zend_function *func,
    zend_execute_data *execute_data,
    zend_string *function_name,
    uint32_t arg_index,
    zend_attribute *attr,
    zend_class_entry *scope)
{
    for (uint32_t i = 0; i < attr->argc; i++) {
        zval val;
        if (zend_get_attribute_value(&val, attr, i, scope) != SUCCESS) {
            if (!EG(exception)) {
                zend_throw_error(NULL, "Could not evaluate Type attribute on %s()",
                    ZSTR_VAL(function_name));
            }
            return false;
        }
        if (Z_TYPE(val) != IS_STRING) {
            zval_ptr_dtor(&val);
            zend_throw_error(NULL, "Type attribute on %s() expects string type expressions",
                ZSTR_VAL(function_name));
            return false;
        }
        bool ok = php_type_validate_argument_zval(func, execute_data, function_name,
            arg_index, Z_STR(val), scope);
        zval_ptr_dtor(&val);
        if (!ok) {
            return false;
        }
    }
    return true;
}

static bool php_type_validate_call_arguments(zend_execute_data *call)
{
    zend_function *func = call->func;
    if (!func || !func->common.attributes) {
        return true;
    }

    zend_class_entry *scope = func->common.scope;
    zend_string *function_name = get_function_or_method_name(func);

    ZEND_HASH_FOREACH_PTR(func->common.attributes, zend_attribute *attr) {
        if (attr->offset != 0 || !zend_string_equals_literal_ci(attr->lcname, "type")) {
            continue;
        }

        uint32_t positional_index = 0;
        for (uint32_t i = 0; i < attr->argc; i++) {
            int arg_index;

            if (attr->args[i].name) {
                arg_index = php_type_find_parameter_index(func, attr->args[i].name);
                if (arg_index < 0) {
                    zend_throw_error(NULL,
                        "Type attribute on %s() references unknown parameter $%s",
                        ZSTR_VAL(function_name), ZSTR_VAL(attr->args[i].name));
                    zend_string_release(function_name);
                    return false;
                }
            } else {
                arg_index = (int)positional_index++;
                if (arg_index >= (int)func->common.num_args) {
                    zend_throw_error(NULL,
                        "Type attribute on %s() has too many positional type expressions",
                        ZSTR_VAL(function_name));
                    zend_string_release(function_name);
                    return false;
                }
            }

            zval val;
            if (zend_get_attribute_value(&val, attr, i, scope) != SUCCESS) {
                if (!EG(exception)) {
                    zend_throw_error(NULL, "Could not evaluate Type attribute on %s()",
                        ZSTR_VAL(function_name));
                }
                zend_string_release(function_name);
                return false;
            }
            if (Z_TYPE(val) != IS_STRING) {
                zval_ptr_dtor(&val);
                zend_throw_error(NULL, "Type attribute on %s() expects string type expressions",
                    ZSTR_VAL(function_name));
                zend_string_release(function_name);
                return false;
            }

            bool ok = php_type_validate_argument_zval(func, call, function_name,
                (uint32_t)arg_index, Z_STR(val), scope);
            zval_ptr_dtor(&val);
            if (!ok) {
                zend_string_release(function_name);
                return false;
            }
        }
    } ZEND_HASH_FOREACH_END();

    ZEND_HASH_FOREACH_PTR(func->common.attributes, zend_attribute *attr) {
        if (attr->offset == 0 || !zend_string_equals_literal_ci(attr->lcname, "type")) {
            continue;
        }

        uint32_t arg_index = attr->offset - 1;
        if (arg_index >= func->common.num_args) {
            continue;
        }

        if (!php_type_validate_argument_from_attr(func, call, function_name,
                arg_index, attr, scope)) {
            zend_string_release(function_name);
            return false;
        }
    } ZEND_HASH_FOREACH_END();

    zend_string_release(function_name);
    return true;
}

static void php_type_throw_return_error(
    zend_string *function_name,
    php_type_compiled *compiled,
    const zval *value,
    php_validate_ctx *ctx)
{
    const char *leaf_name = ctx->has_leaf ? ctx->leaf_type : php_type_zval_value_name(value);

    if (ctx->has_leaf && ctx->path_len > 0) {
        zend_type_error(
            "%s(): Return value must be of type %s, %s given at %s",
            ZSTR_VAL(function_name),
            ZSTR_VAL(compiled->expr),
            leaf_name,
            ctx->path);
    } else {
        zend_type_error(
            "%s(): Return value must be of type %s, %s given",
            ZSTR_VAL(function_name),
            ZSTR_VAL(compiled->expr),
            leaf_name);
    }
}

static void php_type_validate_call_return(zend_execute_data *execute_data, zval *retval)
{
    zend_function *func = execute_data->func;
    if (!func || !func->common.attributes || !retval || EG(exception)) {
        return;
    }

    zend_class_entry *scope = func->common.scope;
    zend_string *function_name = NULL;

    ZEND_HASH_FOREACH_PTR(func->common.attributes, zend_attribute *attr) {
        if (attr->offset != 0 || !zend_string_equals_literal_ci(attr->lcname, "typereturn")) {
            continue;
        }
        if (!function_name) {
            function_name = get_function_or_method_name(func);
        }

        if (attr->argc < 1) {
            zend_throw_error(NULL, "TypeReturn attribute on %s() requires a type expression",
                ZSTR_VAL(function_name));
            zend_string_release(function_name);
            return;
        }

        for (uint32_t i = 0; i < attr->argc; i++) {
            zval val;
            if (zend_get_attribute_value(&val, attr, i, scope) != SUCCESS) {
                if (!EG(exception)) {
                    zend_throw_error(NULL, "Could not evaluate TypeReturn attribute on %s()",
                        ZSTR_VAL(function_name));
                }
                zend_string_release(function_name);
                return;
            }
            if (Z_TYPE(val) != IS_STRING) {
                zval_ptr_dtor(&val);
                zend_throw_error(NULL, "TypeReturn attribute on %s() expects a string type expression",
                    ZSTR_VAL(function_name));
                zend_string_release(function_name);
                return;
            }

            php_type_compiled *compiled = php_type_get_compiled(Z_STR(val));
            zval_ptr_dtor(&val);
            if (!compiled) {
                zend_string_release(function_name);
                return;
            }

            php_validate_ctx ctx;
            if (!php_type_validate_zval(compiled, retval, scope, &ctx)) {
                if (!EG(exception)) {
                    php_type_throw_return_error(function_name, compiled, retval, &ctx);
                }
                zend_string_release(function_name);
                return;
            }
        }
    } ZEND_HASH_FOREACH_END();

    if (function_name) {
        zend_string_release(function_name);
    }
}

static void php_type_abort_call(
    zend_execute_data *execute_data,
    const zend_op *opline,
    zend_execute_data *call)
{
    uint32_t call_info = ZEND_CALL_INFO(call);

    EX(call) = call->prev_execute_data;
    zend_vm_stack_free_args(call);
    if (UNEXPECTED(call_info & ZEND_CALL_HAS_EXTRA_NAMED_PARAMS)) {
        zend_free_extra_named_params(call->extra_named_params);
    }
    if (UNEXPECTED(call_info & ZEND_CALL_RELEASE_THIS)) {
        OBJ_RELEASE(Z_OBJ(call->This));
    } else if (UNEXPECTED(call_info & ZEND_CALL_CLOSURE)) {
        OBJ_RELEASE(ZEND_CLOSURE_OBJECT(call->func));
    }

    php_type_undef_result(opline, execute_data);
    zend_vm_stack_free_call_frame(call);
    execute_data->opline = opline + 1;
}

int php_type_op_do_call(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zend_execute_data *call = EX(call);
    if (!call || !call->func || call->func->type != ZEND_USER_FUNCTION ||
        !call->func->common.attributes) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (php_type_validate_call_arguments(call)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_type_abort_call(execute_data, opline, call);
    return ZEND_USER_OPCODE_CONTINUE;
}

static inline void php_type_observer_begin(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return;
    }
    php_type_byref_cleanup_entered_call(execute_data);
}

static inline void php_type_observer_end(zend_execute_data *execute_data, zval *retval)
{
    if (!TYPEG(caches_initialized)) {
        return;
    }
    php_type_byref_finalize_call(execute_data);
    php_type_validate_call_return(execute_data, retval);
}

static bool php_type_func_accepts_by_ref(const zend_function *func)
{
    if (!func || !func->common.arg_info) {
        return false;
    }
    for (uint32_t i = 0; i < func->common.num_args; i++) {
        if (ZEND_ARG_SEND_MODE(&func->common.arg_info[i]) &
            (ZEND_SEND_BY_REF | ZEND_SEND_PREFER_REF)) {
            return true;
        }
    }
    return false;
}

zend_observer_fcall_handlers php_type_observer_init(zend_execute_data *execute_data)
{
    zend_observer_fcall_handlers handlers = { NULL, NULL };
    zend_function *func = execute_data->func;

    if (!func) {
        return handlers;
    }

    bool needs_end = php_type_func_accepts_by_ref(func);
    if (func->type == ZEND_USER_FUNCTION && func->common.attributes) {
        ZEND_HASH_FOREACH_PTR(func->common.attributes, zend_attribute *attr) {
            if (zend_string_equals_literal_ci(attr->lcname, "typereturn")) {
                needs_end = true;
                break;
            }
        } ZEND_HASH_FOREACH_END();
    }

    if (needs_end) {
        handlers.begin = php_type_observer_begin;
        handlers.end = php_type_observer_end;
    }

    return handlers;
}

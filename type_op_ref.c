#include "type_internal.h"

/* Opcode handlers rejecting reference creation/escape. */

static inline bool php_type_reject_tracked_reference(zval *slot, zend_execute_data *frame)
{
    php_temp_prop *temp = php_temp_prop_find(slot, frame);
    if (!temp) {
        return false;
    }

    php_type_unwrap_property_slot(temp->object, temp->prop_info);
    php_prop_rule *rule = php_get_property_rule(temp->prop_info);
    if (rule) {
        php_throw_property_reference_error_at(temp->prop_info, rule->compiled, temp);
    }
    php_temp_prop_remove(slot);
    return true;
}

static inline void php_type_skipped_result_null(const zend_op *opline, zend_execute_data *execute_data)
{
    if (opline->result_type != IS_UNUSED) {
        ZVAL_NULL(EX_VAR(opline->result.var));
    }
}

static inline zval *php_type_resolve_send_arg(zend_execute_data *execute_data, const zend_op *opline)
{
    if (!EX(call) || opline->op2_type == IS_CONST) {
        /* Named arguments are not placed in the call frame until the SEND
         * handler runs; when rejecting before it, unwinding only sees the
         * already-initialized positional arguments. */
        return NULL;
    }
    return ZEND_CALL_VAR(EX(call), opline->result.var);
}

int php_type_op_forbid_ref(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    bool is_send = opline->opcode == ZEND_SEND_REF ||
        (opline->opcode == ZEND_SEND_FUNC_ARG && php_type_call_sends_by_ref(execute_data));

    if (slot && is_send) {
        php_temp_prop *temp = php_temp_prop_find(slot, execute_data);
        if (temp && php_type_byref_prepare(execute_data, slot, temp)) {
            php_temp_prop_remove(slot);
            return ZEND_USER_OPCODE_DISPATCH;
        }
        if (temp) {
            zval *arg = php_type_resolve_send_arg(execute_data, opline);
            if (arg) {
                /* SEND_REF/SEND_FUNC_ARG would have initialized this slot.
                 * Exception unwinding destroys all call arguments, so avoid
                 * leaving uninitialized memory when we reject before the send. */
                ZVAL_UNDEF(arg);
            } else if (EG(exception)) {
                php_temp_prop_remove(slot);
                php_type_undef_result(opline, execute_data);
                php_type_free_skipped_operands(opline, execute_data);
                return ZEND_USER_OPCODE_CONTINUE;
            }
        }
    }

    if (slot && php_type_reject_tracked_reference(slot, execute_data)) {
        if (!is_send && opline->opcode != ZEND_RETURN_BY_REF) {
            php_type_skipped_result_null(opline, execute_data);
        }
        if (EG(exception)) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_array_element(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (!slot) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (opline->extended_value & ZEND_ARRAY_ELEMENT_REF) {
        if (php_type_reject_tracked_reference(slot, execute_data)) {
            if (opline->opcode == ZEND_INIT_ARRAY && opline->result_type != IS_UNUSED) {
                array_init(EX_VAR(opline->result.var));
            }
            if (EG(exception)) {
                if (opline->opcode != ZEND_INIT_ARRAY) {
                    php_type_undef_result(opline, execute_data);
                }
                php_type_free_skipped_operands(opline, execute_data);
                return ZEND_USER_OPCODE_CONTINUE;
            }
            return ZEND_USER_OPCODE_DISPATCH;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_temp_prop_remove(slot);
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_fetch_obj_func_arg(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    if (opline->result_type != IS_UNUSED) {
        zval *result = EX_VAR(opline->result.var);
        php_temp_prop_remove(result);
    }

    if (!php_type_call_sends_by_ref(execute_data)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zend_object *object = php_type_object_from_op(opline, execute_data);
    zend_string *name = php_type_property_name_from_op(opline, execute_data);
    if (!object || !name) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zend_property_info *prop_info = php_type_find_property_for_object(object, name);
    if (!prop_info || !prop_info->attributes || !php_type_property_has_slot(prop_info)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_prop_rule *rule = php_get_property_rule(prop_info);
    if (!rule) {
        if (EG(exception)) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (opline->result_type != IS_UNUSED) {
        zval *result = EX_VAR(opline->result.var);
        php_temp_prop_replace(execute_data, result, object, prop_info, NULL, NULL);
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_fetch_dim_func_arg(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized) || !php_type_call_sends_by_ref(execute_data)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    if (opline->result_type == IS_UNUSED) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    php_temp_prop *source = op1_slot ? php_temp_prop_find(op1_slot, execute_data) : NULL;
    if (!source) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *result = EX_VAR(opline->result.var);
    php_type_temp_capture_snapshot(source);
    zval *dim = NULL;
    if (opline->op2_type != IS_UNUSED) {
        dim = php_type_op_zval(opline, opline->op2_type, opline->op2, execute_data);
    }
    php_dim_key key;
    memset(&key, 0, sizeof(key));
    if (dim) {
        if (!php_extract_dim_key(dim, &key)) {
            if (op1_slot != result) {
                php_temp_prop_remove(op1_slot);
            }
            php_temp_prop_remove(result);
            return ZEND_USER_OPCODE_DISPATCH;
        }
    } else {
        key.is_append = true;
    }

    php_temp_prop_replace(execute_data, result, source->object, source->prop_info, source, &key);
    if (op1_slot != result) {
        php_temp_prop_remove(op1_slot);
    }
    ZVAL_NULL(result);
    php_type_free_skipped_operands(opline, execute_data);
    execute_data->opline = opline + 1;
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_assign_obj_ref(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zend_object *object = php_type_object_from_op(opline, execute_data);
    if (!object) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    zend_string *name = php_type_property_name_from_op(opline, execute_data);
    if (!name) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    zend_property_info *prop_info = php_type_find_property_for_object(object, name);
    if (!prop_info) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_prop_rule *rule = php_get_property_rule(prop_info);
    if (!rule) {
        if (EG(exception)) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_throw_property_reference_error(prop_info, rule->compiled);
    php_type_undef_result(opline, execute_data);
    php_type_free_skipped_operands(opline, execute_data);
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_assign_ref(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    zval *op2_slot = php_type_op_slot(opline, opline->op2_type, opline->op2, execute_data);
    php_temp_prop *op1_temp = op1_slot ? php_temp_prop_find(op1_slot, execute_data) : NULL;
    php_temp_prop *op2_temp = op2_slot ? php_temp_prop_find(op2_slot, execute_data) : NULL;
    php_temp_prop *prop_temp = op1_temp ? op1_temp : op2_temp;

    if (prop_temp) {
        php_prop_rule *rule = php_get_property_rule(prop_temp->prop_info);
        if (rule) {
            php_throw_property_reference_error_at(prop_temp->prop_info, rule->compiled, prop_temp);
        }
        if (op1_slot) {
            php_temp_prop_remove(op1_slot);
        }
        if (op2_slot && op2_slot != op1_slot) {
            php_temp_prop_remove(op2_slot);
        }
        if (EG(exception)) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (op1_slot) {
        php_temp_prop_remove(op1_slot);
    }
    if (op2_slot && op2_slot != op1_slot) {
        php_temp_prop_remove(op2_slot);
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

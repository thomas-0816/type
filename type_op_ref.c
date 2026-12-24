#include "type_internal.h"

/* Opcode handlers rejecting reference creation/escape. */

static inline bool php_type_reject_tracked_reference(zval *slot, zend_execute_data *frame)
{
    php_temp_prop *temp = php_temp_prop_find(slot, frame);
    if (!temp) {
        return false;
    }

    php_prop_rule *rule = php_get_property_rule(temp->prop_info);
    if (rule) {
        php_throw_property_reference_error_at(temp->prop_info, rule->compiled, temp);
    }
    php_temp_prop_remove(slot);
    return true;
}

static inline bool php_type_call_sends_by_ref(zend_execute_data *execute_data)
{
    zend_execute_data *call = EX(call);
    return call && (ZEND_CALL_INFO(call) & ZEND_CALL_SEND_ARG_BY_REF) != 0;
}

static inline void php_type_skipped_result_null(const zend_op *opline, zend_execute_data *execute_data)
{
    if (opline->result_type != IS_UNUSED) {
        ZVAL_NULL(EX_VAR(opline->result.var));
    }
}

int php_type_op_forbid_ref(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (slot && php_type_reject_tracked_reference(slot, execute_data)) {
        if (opline->opcode != ZEND_SEND_REF && opline->opcode != ZEND_RETURN_BY_REF) {
            php_type_skipped_result_null(opline, execute_data);
        }
        return EG(exception) ? ZEND_USER_OPCODE_CONTINUE : ZEND_USER_OPCODE_DISPATCH;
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
            return EG(exception) ? ZEND_USER_OPCODE_CONTINUE : ZEND_USER_OPCODE_DISPATCH;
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
            php_type_skipped_result_null(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_throw_property_reference_error(prop_info, rule->compiled);
    php_type_skipped_result_null(opline, execute_data);
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_fetch_dim_func_arg(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized) || !php_type_call_sends_by_ref(execute_data)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (op1_slot && php_type_reject_tracked_reference(op1_slot, execute_data)) {
        php_type_skipped_result_null(opline, execute_data);
        return EG(exception) ? ZEND_USER_OPCODE_CONTINUE : ZEND_USER_OPCODE_DISPATCH;
    }
    return ZEND_USER_OPCODE_DISPATCH;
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
        return EG(exception) ? ZEND_USER_OPCODE_CONTINUE : ZEND_USER_OPCODE_DISPATCH;
    }

    php_throw_property_reference_error(prop_info, rule->compiled);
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
        return EG(exception) ? ZEND_USER_OPCODE_CONTINUE : ZEND_USER_OPCODE_DISPATCH;
    }

    if (op1_slot) {
        php_temp_prop_remove(op1_slot);
    }
    if (op2_slot && op2_slot != op1_slot) {
        php_temp_prop_remove(op2_slot);
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

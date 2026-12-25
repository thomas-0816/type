#include "type_internal.h"

/* Property write, compound-op, and increment/decrement handlers. */

int php_type_op_assign_obj(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    const zend_op *data_op = opline + 1;

    if (data_op->opcode != ZEND_OP_DATA) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *value = php_type_op_zval(data_op, data_op->op1_type, data_op->op1, execute_data);
    if (!value) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (!php_type_validate_property_assignment(execute_data, opline, value)) {
        php_type_undef_result(opline, execute_data);
        php_type_free_skipped_operands(opline, execute_data);
        return ZEND_USER_OPCODE_CONTINUE;
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_fetch_obj_w(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    if (opline->result_type == IS_UNUSED) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *result = EX_VAR(opline->result.var);
    zend_object *object = php_type_object_from_op(opline, execute_data);
    zend_string *name = php_type_property_name_from_op(opline, execute_data);
    zend_property_info *prop_info = NULL;

    if (object && name) {
        prop_info = php_type_find_property_for_object(object, name);
    }

    if (prop_info && prop_info->attributes && php_type_property_has_slot(prop_info)) {
        php_prop_rule *rule = php_get_property_rule(prop_info);
        if (EG(exception)) {
            php_temp_prop_remove(result);
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        if (rule) {
            php_temp_prop_replace(execute_data, result, object, prop_info, NULL, NULL);
            return ZEND_USER_OPCODE_DISPATCH;
        }
    }

    php_temp_prop_remove(result);
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_fetch_dim_w(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    if (opline->result_type == IS_UNUSED) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *result = EX_VAR(opline->result.var);
    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    php_temp_prop *source = op1_slot ? php_temp_prop_find(op1_slot, execute_data) : NULL;

    if (!source) {
        php_temp_prop_remove(result);
        return ZEND_USER_OPCODE_DISPATCH;
    }

    bool targets_byref = php_type_chain_targets_byref_arg(opline, execute_data);
    if (targets_byref) {
        php_type_temp_capture_snapshot(source);
    }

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
    if (targets_byref) {
        ZVAL_NULL(result);
        php_type_free_skipped_operands(opline, execute_data);
        execute_data->opline = opline + 1;
        return ZEND_USER_OPCODE_CONTINUE;
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_assign_dim(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (!op1_slot) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_temp_prop *temp = php_temp_prop_find(op1_slot, execute_data);
    if (!temp) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *data_op = opline + 1;
    if (data_op->opcode != ZEND_OP_DATA) {
        php_temp_prop_remove(op1_slot);
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *value = php_type_op_zval(data_op, data_op->op1_type, data_op->op1, execute_data);
    zval *dim = NULL;
    if (opline->op2_type != IS_UNUSED) {
        dim = php_type_op_zval(opline, opline->op2_type, opline->op2, execute_data);
    }

    php_prop_rule *rule = php_get_property_rule(temp->prop_info);
    if (!rule) {
        bool failed = EG(exception) != NULL;
        php_temp_prop_remove(op1_slot);
        if (failed) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    if (!value) {
        php_temp_prop_remove(op1_slot);
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zend_property_info *prop_info = temp->prop_info;
    php_validate_ctx ctx;
    php_type_sim_result sim = php_type_simulate_dim_write(
        prop_info, rule, temp, value, dim, &ctx);
    php_temp_prop_remove(op1_slot);

    if (sim == PHP_TYPE_SIM_VALID || sim == PHP_TYPE_SIM_SKIP) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (sim == PHP_TYPE_SIM_INVALID) {
        if (!EG(exception)) {
            php_throw_property_type_error(prop_info, rule->compiled, value, &ctx);
        }
    }
    php_type_undef_result(opline, execute_data);
    php_type_free_skipped_operands(opline, execute_data);
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_assign_obj_op(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    const zend_op *data_op = opline + 1;
    if (data_op->opcode != ZEND_OP_DATA) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *rhs = php_type_op_zval(data_op, data_op->op1_type, data_op->op1, execute_data);
    if (!rhs) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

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

    if (!php_type_property_has_slot(prop_info)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    zval *slot = OBJ_PROP(object, prop_info->offset);
    while (Z_ISREF_P(slot)) {
        slot = Z_REFVAL_P(slot);
    }
    if (Z_TYPE_P(slot) == IS_UNDEF) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval result;
    ZVAL_UNDEF(&result);
    php_type_sim_result sim = php_type_prepare_binary_result(
        opline->extended_value, slot, rhs, &result);
    if (sim == PHP_TYPE_SIM_SKIP) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (sim != PHP_TYPE_SIM_VALID) {
        if (Z_TYPE(result) != IS_UNDEF) {
            zval_ptr_dtor(&result);
        }
        php_type_undef_result(opline, execute_data);
        php_type_free_skipped_operands(opline, execute_data);
        return ZEND_USER_OPCODE_CONTINUE;
    }

    php_validate_ctx ctx;
    bool valid = php_type_validate_zval(rule->compiled, &result, prop_info->ce, &ctx);
    if (!valid) {
        if (!EG(exception)) {
            php_throw_property_type_error(prop_info, rule->compiled, &result, &ctx);
        }
        zval_ptr_dtor(&result);
        php_type_undef_result(opline, execute_data);
        php_type_free_skipped_operands(opline, execute_data);
        return ZEND_USER_OPCODE_CONTINUE;
    }
    zval_ptr_dtor(&result);
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_assign_dim_op(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    const zend_op *data_op = opline + 1;
    if (data_op->opcode != ZEND_OP_DATA) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (!op1_slot) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    php_temp_prop *temp = php_temp_prop_find(op1_slot, execute_data);
    if (!temp) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval *rhs = php_type_op_zval(data_op, data_op->op1_type, data_op->op1, execute_data);
    zval *dim = NULL;
    if (opline->op2_type != IS_UNUSED) {
        dim = php_type_op_zval(opline, opline->op2_type, opline->op2, execute_data);
    }

    php_prop_rule *rule = php_get_property_rule(temp->prop_info);
    if (!rule) {
        bool failed = EG(exception) != NULL;
        php_temp_prop_remove(op1_slot);
        if (failed) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (!rhs) {
        php_temp_prop_remove(op1_slot);
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zend_property_info *prop_info = temp->prop_info;
    php_validate_ctx ctx;
    php_type_sim_result sim = php_type_simulate_dim_op(
        prop_info, rule, temp, opline->extended_value, rhs, dim, &ctx);
    php_temp_prop_remove(op1_slot);

    if (sim == PHP_TYPE_SIM_VALID || sim == PHP_TYPE_SIM_SKIP) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (sim == PHP_TYPE_SIM_INVALID) {
        if (!EG(exception)) {
            php_throw_property_type_error(prop_info, rule->compiled, rhs, &ctx);
        }
    }
    php_type_undef_result(opline, execute_data);
    php_type_free_skipped_operands(opline, execute_data);
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_unary(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    const zend_op *opline = execute_data->opline;
    zval *op1_slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (!op1_slot) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    php_temp_prop *temp = php_temp_prop_find(op1_slot, execute_data);
    if (!temp) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_prop_rule *rule = php_get_property_rule(temp->prop_info);
    if (!rule) {
        bool failed = EG(exception) != NULL;
        php_temp_prop_remove(op1_slot);
        if (failed) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    bool increment = (opline->opcode == ZEND_PRE_INC || opline->opcode == ZEND_POST_INC);
    zend_property_info *prop_info = temp->prop_info;
    php_validate_ctx ctx;
    php_type_sim_result sim = php_type_simulate_dim_unary(
        prop_info, rule, temp, increment, &ctx);
    php_temp_prop_remove(op1_slot);

    if (sim == PHP_TYPE_SIM_VALID || sim == PHP_TYPE_SIM_SKIP) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (sim == PHP_TYPE_SIM_INVALID) {
        if (!EG(exception)) {
            zval dummy;
            ZVAL_NULL(&dummy);
            php_throw_property_type_error(prop_info, rule->compiled, &dummy, &ctx);
        }
    }
    php_type_undef_result(opline, execute_data);
    php_type_free_skipped_operands(opline, execute_data);
    return ZEND_USER_OPCODE_CONTINUE;
}

int php_type_op_unary_obj(zend_execute_data *execute_data)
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

    if (!php_type_property_has_slot(prop_info)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    zval *slot = OBJ_PROP(object, prop_info->offset);
    while (Z_ISREF_P(slot)) {
        slot = Z_REFVAL_P(slot);
    }
    if (Z_TYPE_P(slot) == IS_UNDEF) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    if (Z_TYPE_P(slot) == IS_ARRAY || Z_TYPE_P(slot) == IS_OBJECT ||
        Z_TYPE_P(slot) == IS_RESOURCE) {
        return ZEND_USER_OPCODE_DISPATCH;
    }

    zval result;
    ZVAL_COPY_DEREF(&result, slot);
    bool increment = (opline->opcode == ZEND_PRE_INC_OBJ || opline->opcode == ZEND_POST_INC_OBJ);
    zend_result status = increment ? increment_function(&result) : decrement_function(&result);
    if (status != SUCCESS) {
        zval_ptr_dtor(&result);
        if (EG(exception)) {
            php_type_undef_result(opline, execute_data);
            php_type_free_skipped_operands(opline, execute_data);
            return ZEND_USER_OPCODE_CONTINUE;
        }
        return ZEND_USER_OPCODE_DISPATCH;
    }

    php_validate_ctx ctx;
    if (!php_type_validate_zval(rule->compiled, &result, prop_info->ce, &ctx)) {
        if (!EG(exception)) {
            php_throw_property_type_error(prop_info, rule->compiled, &result, &ctx);
        }
        zval_ptr_dtor(&result);
        php_type_undef_result(opline, execute_data);
        php_type_free_skipped_operands(opline, execute_data);
        return ZEND_USER_OPCODE_CONTINUE;
    }
    zval_ptr_dtor(&result);
    return ZEND_USER_OPCODE_DISPATCH;
}

int php_type_op_clear_slot(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized)) {
        return ZEND_USER_OPCODE_DISPATCH;
    }
    const zend_op *opline = execute_data->opline;
    zval *slot = php_type_op_slot(opline, opline->op1_type, opline->op1, execute_data);
    if (slot) {
        php_temp_prop_remove(slot);
    }
    return ZEND_USER_OPCODE_DISPATCH;
}

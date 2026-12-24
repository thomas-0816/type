#include "type_internal.h"

/* Simulated property updates for validation before mutation. */

php_type_sim_result php_type_simulate_dim_write(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    zval *new_value,
    zval *dim,
    php_validate_ctx *ctx)
{
    if (php_temp_prop_has_append(temp)) {
        return PHP_TYPE_SIM_SKIP;
    }
    zval work;
    if (!php_type_prepare_property_work(prop_info, temp, &work)) {
        return PHP_TYPE_SIM_SKIP;
    }

    HashTable *current = php_type_walk_create(&work, temp->path, temp->path_count);
    if (!current) {
        zval_ptr_dtor(&work);
        return PHP_TYPE_SIM_SKIP;
    }

    php_dim_key final_key;
    php_dim_key *final_key_ptr = NULL;
    if (dim) {
        if (!php_extract_dim_key(dim, &final_key)) {
            zval_ptr_dtor(&work);
            return PHP_TYPE_SIM_SKIP;
        }
        final_key_ptr = &final_key;
    }

    php_array_assign_dim(current, final_key_ptr, new_value);

    bool valid = php_type_validate_zval(rule->compiled, &work, prop_info->ce, ctx);
    zval_ptr_dtor(&work);
    if (valid) {
        return PHP_TYPE_SIM_VALID;
    }
    return EG(exception) ? PHP_TYPE_SIM_ERROR : PHP_TYPE_SIM_INVALID;
}

static inline zend_result php_type_apply_binary(uint32_t opcode, zval *result, zval *op1, zval *op2)
{
    switch (opcode) {
        case ZEND_ADD: return add_function(result, op1, op2);
        case ZEND_SUB: return sub_function(result, op1, op2);
        case ZEND_MUL: return mul_function(result, op1, op2);
        case ZEND_DIV: return div_function(result, op1, op2);
        case ZEND_MOD: return mod_function(result, op1, op2);
        case ZEND_SL: return shift_left_function(result, op1, op2);
        case ZEND_SR: return shift_right_function(result, op1, op2);
        case ZEND_CONCAT: return concat_function(result, op1, op2);
        case ZEND_BW_OR: return bitwise_or_function(result, op1, op2);
        case ZEND_BW_AND: return bitwise_and_function(result, op1, op2);
        case ZEND_BW_XOR: return bitwise_xor_function(result, op1, op2);
        case ZEND_POW: return pow_function(result, op1, op2);
        default: return FAILURE;
    }
}

static inline bool php_type_binary_supported(uint32_t opcode, const zval *op1, const zval *op2)
{
    uint8_t t1 = Z_TYPE_P(op1);
    uint8_t t2 = Z_TYPE_P(op2);

    if (t1 == IS_OBJECT || t2 == IS_OBJECT ||
        t1 == IS_RESOURCE || t2 == IS_RESOURCE) {
        return false;
    }
    if (t1 == IS_ARRAY || t2 == IS_ARRAY) {
        return opcode == ZEND_ADD && t1 == IS_ARRAY && t2 == IS_ARRAY;
    }
    return true;
}

php_type_sim_result php_type_prepare_binary_result(
    uint32_t opcode,
    zval *lhs,
    zval *rhs,
    zval *out)
{
    while (Z_ISREF_P(lhs)) {
        lhs = Z_REFVAL_P(lhs);
    }
    while (Z_ISREF_P(rhs)) {
        rhs = Z_REFVAL_P(rhs);
    }

    if (!php_type_binary_supported(opcode, lhs, rhs)) {
        return PHP_TYPE_SIM_SKIP;
    }

    zval a, b;
    ZVAL_COPY_DEREF(&a, lhs);
    ZVAL_COPY_DEREF(&b, rhs);
    ZVAL_UNDEF(out);

    zend_result status = php_type_apply_binary(opcode, out, &a, &b);
    zval_ptr_dtor(&a);
    zval_ptr_dtor(&b);

    if (status != SUCCESS) {
        if (Z_TYPE_P(out) != IS_UNDEF) {
            zval_ptr_dtor(out);
        }
        return EG(exception) ? PHP_TYPE_SIM_ERROR : PHP_TYPE_SIM_SKIP;
    }

    return PHP_TYPE_SIM_VALID;
}

php_type_sim_result php_type_simulate_dim_op(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    uint32_t opcode,
    zval *rhs,
    zval *dim,
    php_validate_ctx *ctx)
{
    if (php_temp_prop_has_append(temp)) {
        return PHP_TYPE_SIM_SKIP;
    }
    zval work;
    if (!php_type_prepare_property_work(prop_info, temp, &work)) {
        return PHP_TYPE_SIM_SKIP;
    }

    HashTable *current = php_type_walk_create(&work, temp->path, temp->path_count);
    if (!current) {
        zval_ptr_dtor(&work);
        return PHP_TYPE_SIM_SKIP;
    }

    php_dim_key key;
    php_dim_key *key_ptr = NULL;
    if (dim) {
        if (!php_extract_dim_key(dim, &key)) {
            zval_ptr_dtor(&work);
            return PHP_TYPE_SIM_SKIP;
        }
        key_ptr = &key;
    } else {
        key.is_string = false;
        key.index = current->nNextFreeElement;
        key_ptr = &key;
    }

    zval null_value;
    ZVAL_NULL(&null_value);
    zval *lhs = php_array_find_dim(current, key_ptr);
    if (!lhs) {
        lhs = &null_value;
    }

    zval result;
    ZVAL_UNDEF(&result);
    php_type_sim_result sim = php_type_prepare_binary_result(opcode, lhs, rhs, &result);
    if (sim == PHP_TYPE_SIM_VALID) {
        php_array_assign_dim(current, key_ptr, &result);
        zval_ptr_dtor(&result);
        sim = php_type_validate_zval(rule->compiled, &work, prop_info->ce, ctx)
            ? PHP_TYPE_SIM_VALID
            : (EG(exception) ? PHP_TYPE_SIM_ERROR : PHP_TYPE_SIM_INVALID);
    } else if (Z_TYPE(result) != IS_UNDEF) {
        zval_ptr_dtor(&result);
    }

    zval_ptr_dtor(&work);
    return sim;
}

php_type_sim_result php_type_simulate_dim_unary(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    bool increment,
    php_validate_ctx *ctx)
{
    if (temp->path_count == 0 || php_temp_prop_has_append(temp)) {
        return PHP_TYPE_SIM_SKIP;
    }

    zval work;
    if (!php_type_prepare_property_work(prop_info, temp, &work)) {
        return PHP_TYPE_SIM_SKIP;
    }

    HashTable *parent = php_type_walk_create(&work, temp->path, temp->path_count - 1);
    if (!parent) {
        zval_ptr_dtor(&work);
        return PHP_TYPE_SIM_SKIP;
    }

    php_dim_key *key = &temp->path[temp->path_count - 1];
    zval null_value;
    ZVAL_NULL(&null_value);
    zval *target = php_array_find_dim(parent, key);
    if (!target) {
        target = &null_value;
    }
    while (Z_ISREF_P(target)) {
        target = Z_REFVAL_P(target);
    }

    uint8_t t = Z_TYPE_P(target);
    if (t == IS_OBJECT || t == IS_RESOURCE || t == IS_ARRAY) {
        zval_ptr_dtor(&work);
        return PHP_TYPE_SIM_SKIP;
    }

    zval result;
    ZVAL_COPY_DEREF(&result, target);
    zend_result status = increment ? increment_function(&result) : decrement_function(&result);
    if (status != SUCCESS) {
        zval_ptr_dtor(&result);
        zval_ptr_dtor(&work);
        return EG(exception) ? PHP_TYPE_SIM_ERROR : PHP_TYPE_SIM_SKIP;
    }

    php_array_assign_dim(parent, key, &result);
    zval_ptr_dtor(&result);

    bool valid = php_type_validate_zval(rule->compiled, &work, prop_info->ce, ctx);
    zval_ptr_dtor(&work);
    if (valid) {
        return PHP_TYPE_SIM_VALID;
    }
    return EG(exception) ? PHP_TYPE_SIM_ERROR : PHP_TYPE_SIM_INVALID;
}

/* Copyright (c) Pigeonhole authors, see top-level COPYING file */

/* Comparator 'i;unicode-casemap':
 *
 */

#include "lib.h"
#include "str.h"
#include "unichar.h"

#include "sieve-common.h"
#include "sieve-comparators.h"

/*
 * Comparator implementation
 */

static int
cmp_i_unicode_casemap_compare(const struct sieve_comparator *cmp,
			      const char *val1, size_t val1_size, const char *val2,
			      size_t val2_size)
{
	string_t *value_a = t_str_new(val1_size);
	string_t *value_b = t_str_new(val2_size);

	uni_utf8_to_decomposed_titlecase(val1, val1_size, value_a);
	uni_utf8_to_decomposed_titlecase(val2, val2_size, value_b);

	return i_octet_comparator.compare(cmp, str_c(value_a), str_len(value_a),
					  str_c(value_b), str_len(value_b));
}

static bool
cmp_i_unicode_casemap_char_match(const struct sieve_comparator *cmp ATTR_UNUSED,
				 const char **val, const char *val_end,
				 const char **key, const char *key_end)
{
	const char *val_begin = *val;
	const char *key_begin = *key;

	while (*val < val_end && *key < key_end) {
		unichar_t val_chr, key_chr;
		int val_len = uni_utf8_get_char_n(*val, val_end - *val,
						  &val_chr);
		int key_len = uni_utf8_get_char_n(*key, key_end - *key,
						  &key_chr);

		/* Not at the beginning of a valid character. The search moves by
		   bytes, so val can be inside one. */
		if (val_len <= 0 || key_len <= 0)
			break;
		if (uni_ucs4_to_titlecase(val_chr) !=
		    uni_ucs4_to_titlecase(key_chr))
			break;
		(*val) += val_len;
		(*key) += key_len;
	}

	i_assert(*val <= val_end);
	i_assert(*key <= key_end);

	if (*key < key_end) {
		/* Reset */
		*val = val_begin;
		*key = key_begin;

		return FALSE;
	}

	return TRUE;
}

static bool
cmp_i_unicode_casemap_char_skip(const struct sieve_comparator *cmp ATTR_UNUSED,
				const char **val, const char *val_end)
{
	if (*val >= val_end)
		return FALSE;
	unichar_t chr;
	int len = uni_utf8_get_char_n(*val, val_end - *val, &chr);
	(*val) += (len > 0 ? len : 1);
	return TRUE;
}

/* RFC 5051, Section 2, step (1)(b): a string that isn't valid UTF-8 is compared
   unchanged with i;octet. */
static bool
cmp_i_unicode_casemap_is_valid(const struct sieve_comparator *cmp ATTR_UNUSED,
			       const char *str, size_t size)
{
	return uni_utf8_data_is_valid((const unsigned char *)str, size);
}

/*
 * Comparator object
 */

const struct sieve_comparator_def i_unicode_casemap_comparator = {
	SIEVE_OBJECT("i;unicode-casemap",
		&comparator_operand, SIEVE_COMPARATOR_I_UNICODE_CASEMAP),
	.flags =
		SIEVE_COMPARATOR_FLAG_EQUALITY |
		SIEVE_COMPARATOR_FLAG_SUBSTRING_MATCH |
		SIEVE_COMPARATOR_FLAG_PREFIX_MATCH,
	.compare = cmp_i_unicode_casemap_compare,
	.char_match = cmp_i_unicode_casemap_char_match,
	.char_skip = cmp_i_unicode_casemap_char_skip,
	.is_valid = cmp_i_unicode_casemap_is_valid,
};

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#define MAXLEN 100
#define EPSILON 1e-9

#include "../include/calculator.h"

#define NUM(n)       { .type = TYPE_NUM, .value.num = (n) }
#define CHAR(t, c)   { .type = (t), .value.chr = (c) }
#define IDENT(c)     CHAR(TYPE_IDENTIFIER, c)

typedef struct {
	const char *input;
	myarray output;
	tokenize_status status;
} tokenizer_test_item;

static tokenizer_test_item list[] = {
	{
		.input = "(5+5)",
		.output = {
			.data = {
				[0] = CHAR(TYPE_BRACE_OPEN, '('),
				[1] = NUM(5),
				[2] = CHAR(TYPE_PLUS, '+'),
				[3] = NUM(5),
				[4] = CHAR(TYPE_BRACE_CLOSED, ')'),
			},
			.top = 4
		},
		.status = TOKENIZE_SUCCESS
	},
	{
		.input = "b/aa",
		.output = {
			.data = {
				[0] = IDENT('b'),
				[1] = CHAR(TYPE_DIV, '/'),
				[2] = IDENT('a'),
				//[3] = IDENT('a')
			},
			.top = 2
		},
		.status = TOKENIZE_EXCESSIVE_LETTERS
	},

	{
		.input = "1%10",
		.output = {
			.data = {
				[0] = NUM(1),
			},
			.top = 0
		},
		.status = TOKENIZE_ILLEGAL_CHARACTERS
	}
};

static bool test_tokenizer(tokenizer_test_item list_item);
static bool test_tokenizer_capacity(void);

int main()
{	
	int failures = 0;
	int tokenizer_tests_passed = 0;

	int size = sizeof(list)/sizeof(list[0]);
	for (int i=0; i < size; ++i) {
		if (test_tokenizer(list[i])) {
			++tokenizer_tests_passed;
		} else {
			++failures;
		}
	}

	printf("TOKENIZER TEST: %d/%d\n", tokenizer_tests_passed, size);
	printf("TOKENIZER OVERFLOW HANDLING CHECK: %d\n", test_tokenizer_capacity());

	return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}

static bool test_tokenizer(tokenizer_test_item list_item) {
	myarray tokens = {0};
	init(&tokens);

	tokenize_status ts = tokenize(list_item.input, &tokens);

	if (ts != list_item.status) {
		printf("WRONG STATUS: %d\n", list_item.status);
		return false;
	}
	if (tokens.top != list_item.output.top) {
		printf("WRONG TOP: %d\n", list_item.output.top);
		return false;
	}

	for (int i=0; i < tokens.top; i++) {
		item token = tokens.data[i];
		item test_token = list_item.output.data[i];

		if (token.type != test_token.type) {
			printf("MISMATCHED TOKEN TYPE: %u\n", test_token.type);
			return false;
		}
		if (token.type == TYPE_NUM && token.value.num != test_token.value.num) {
			printf("MISMATCHED NUMBER: %f\n", test_token.value.num);
			return false;
		}
		if (token.type != TYPE_NUM && token.value.chr != test_token.value.chr) {
			printf("MISMATCHED CHARACTER: %c\n", test_token.value.chr);
			return false;
		}
	}

	return true;
}

static bool test_tokenizer_capacity(void) {
	myarray tokens = {0};
	static int big_value = MAXLEN*2;
	char input[big_value+1];

	for (int i = 0; i < big_value; i=i+2) {
		input[i] = '5';
		input[i+1] = '+';
	}

	input[big_value] = '\0';

	tokenize_status ts = tokenize(input, &tokens);

	return ts == TOKENIZE_TOO_MANY_TOKENS;
}

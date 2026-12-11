#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>

#define EPSILON 1e-9

typedef enum {
    ARITY_NONE,
	ARITY_UNARY,
	ARITY_BINARY,
} operator_arity;

typedef enum {
	ASSOC_NONE,
	ASSOC_LEFT,
	ASSOC_RIGHT,
} operator_associativity;

typedef enum {
	CATEGORY_OPERAND,
	CATEGORY_OPERATOR,
	CATEGORY_DELIMITER,
	CATEGORY_INVALID,
} token_category;

typedef struct {
	token_category category;
	unsigned int precedence;
	operator_arity arity;
	operator_associativity associativity;
} token_metadata;

typedef enum {
	EXPECT_OPERAND,
	EXPECT_OPERATOR
} parser_state;

#include "include/calculator.h"

// Logic helpers:
static tokenize_status process_character(const char **curr, myarray *tokens);
static void normalize_unary(myarray *tokens);
static parse_status transition_state(parser_state *state, token_type type);
static bool handle_delimiters(myarray *rpn, myarray *op_stack, item token);
static bool handle_operators(myarray *rpn, myarray *op_stack, item token);
static evaluate_status apply_binary_operator(double lhs, double rhs, token_type op, double *result);

// Helper functions:
static bool char_lookup(char chr, token_type *type);
static token_metadata metadata_lookup(token_type type);

// Constructors:
static item make_num(double num);
static item make_char(token_type type, char chr);
/*
   1. On many push'es I need to check if stack is full (MAXSIZED)
   2. Invariant of evaluate: check if enough operands on the stack during operation, and that there is exactly one number on the stack in the end.
*/

const char *handler(error_stage stage, unsigned int exit_code) {
	if (stage == STAGE_TOKENIZER) {
		if (exit_code == TOKENIZE_EXCESSIVE_LETTERS)
			return "EXCESSIVE LETTERS";
		if (exit_code == TOKENIZE_TOO_MANY_TOKENS)
			return "TOO MANY TOKENS (PUSH OVERFLOW)";
		if (exit_code == TOKENIZE_ILLEGAL_CHARACTERS)
			return "ILLEGAL CHARACTERS";
	}

	if (stage == STAGE_PARSER) {
		if (exit_code == PARSE_UNBALANCED_PARENTHESES)
			return "UNBALANCED PARENTHESES";
		if (exit_code == PARSE_MALFORMED_TOKEN_INPUT)
			return "MALFORMEND TOKEN INPUT";
	}

	if (stage == STAGE_RPN_CONVERTER) {
		if (exit_code == RPN_ERROR)
			return "RPN CONVERSION ERROR";
	}
	if (stage == STAGE_EVALUATOR) {
		if (exit_code == EVALUATE_DIVISION_BY_ZERO)
			return "DIVISION BY ZERO";
		if (exit_code == EVALUATE_ERROR)
			return "EVALUATION ERROR";
	}

	return "";
}

// NOTE: ### Main Logic ###

static tokenize_status process_character(const char **curr, myarray *tokens) {
	token_type type;

	const char *substring = *curr;
	char current_char = *substring;
	char next_char = substring[1]; // this works, since string is '\0' terminated

	if (char_lookup(current_char, &type)) {
		if (!push_item(tokens, make_char(type, current_char))) {
			return TOKENIZE_TOO_MANY_TOKENS;
		}
	}
	else if (isdigit((unsigned char)current_char)) {
		char *endptr;
		double num = strtod(substring, &endptr);

		if (!push_item(tokens, make_num(num))) {
			return TOKENIZE_TOO_MANY_TOKENS;
		}

		*curr = endptr-1; // pointer arithmetic
	}
	else if (isalpha((unsigned char)current_char)) {
		if (!push_item(tokens, make_char(TYPE_IDENTIFIER, current_char))) {
			return TOKENIZE_TOO_MANY_TOKENS;
		}
		if (next_char != '\0' && isalpha((unsigned char)next_char)) {
			return TOKENIZE_EXCESSIVE_LETTERS;
		}
	}
	else if (isspace((unsigned char)current_char)) {
		// skip empty characters
	}

	else {
		return TOKENIZE_ILLEGAL_CHARACTERS;
	}

	return TOKENIZE_SUCCESS;
}

tokenize_status tokenize(const char *expr, myarray *tokens) {
	const char *curr = &expr[0];
	while (*curr != '\0') {
		tokenize_status ts = process_character(&curr, tokens);
		if (ts != TOKENIZE_SUCCESS) {
			return ts;
		}
		curr++;
	}

	return TOKENIZE_SUCCESS;
}

parse_status check_parentheses(const myarray *ptr) { // simple counter, since only one delimiter type
	int depth = 0;
	for (int i = 0; i <= ptr->top; ++i) {
		token_type type = ptr->data[i].type;
		if (type == TYPE_BRACE_OPEN) {
			++depth;
		}
		else if (type == TYPE_BRACE_CLOSED && depth > 0) {
			--depth;
		}
		else if (type == TYPE_BRACE_CLOSED && depth == 0) {
			return PARSE_UNBALANCED_PARENTHESES;
		}
	}

	if (depth != 0) {
		return PARSE_UNBALANCED_PARENTHESES;
	}

	return PARSE_SUCCESS;
}

static void normalize_unary(myarray *tokens) {
	for (int i = 0; i <= tokens->top; ++i) {
		item *token = &tokens->data[i];
		if (token->type != TYPE_MINUS && token->type != TYPE_PLUS) {
			continue;
		}

		if (i == 0) {
			token->type =(token->type == TYPE_MINUS) ? TYPE_NEGATE : TYPE_POSITIVE;
			continue;
		}

		token_type prev = tokens->data[i-1].type;
		token_metadata metadata_prev = metadata_lookup(prev);

		bool unary_context = metadata_prev.category == CATEGORY_OPERATOR || prev == TYPE_BRACE_OPEN;

		if (unary_context) {
			token->type =(token->type == TYPE_MINUS) ? TYPE_NEGATE : TYPE_POSITIVE; 
		}
	}
}

static parse_status transition_state(parser_state *state, token_type type) {
	token_metadata metadata = metadata_lookup(type);

	if (*state == EXPECT_OPERAND) {
		if (metadata.category == CATEGORY_OPERAND) {
			*state = EXPECT_OPERATOR;
			return PARSE_SUCCESS;
		}
		else if (type == TYPE_BRACE_OPEN || metadata.arity == ARITY_UNARY) {
			return PARSE_SUCCESS;
		}
	}
	if (*state == EXPECT_OPERATOR) {
		if (metadata.arity == ARITY_BINARY) {
			*state = EXPECT_OPERAND;
			return PARSE_SUCCESS;
		}
		else if (type == TYPE_BRACE_CLOSED) {
			return PARSE_SUCCESS;
		}
	}

	return PARSE_MALFORMED_TOKEN_INPUT;
}

parse_status validate(myarray *tokens) {
	parser_state state = EXPECT_OPERAND;

	normalize_unary(tokens);

	for (int i = 0; i <= tokens->top; ++i) {
		parse_status ps = transition_state(&state, tokens->data[i].type);
		if (ps != PARSE_SUCCESS) {
			return ps;
		}
	}

	if (state != EXPECT_OPERATOR) {
		return PARSE_MALFORMED_TOKEN_INPUT;
	}

	return PARSE_SUCCESS;
}

static bool handle_delimiters(myarray *rpn, myarray *op_stack, item token) {
	if (token.type == TYPE_BRACE_OPEN) {
		return push_item(op_stack, token);
	}

	// TYPE_BRACE_CLOSED:
	while (!is_empty(op_stack)) {
		item op_top = op_stack->data[op_stack->top];

		if (op_top.type == TYPE_BRACE_OPEN) {
			pop(op_stack, NULL);
			return true;
		}

		if (!push_item(rpn, op_top)) {
			return false;
		}

		pop(op_stack, NULL);
	}

	return false;
}

static bool handle_operators(myarray *rpn, myarray *op_stack, item token) {
	token_metadata metadata = metadata_lookup(token.type);

	while (!is_empty(op_stack)) {
		item op_top = op_stack->data[op_stack->top];
		token_metadata top_metadata = metadata_lookup(op_top.type);

		if (op_top.type == TYPE_BRACE_OPEN) {
			break; // So that operators pas the '(' barrier don't get accidentally popped
		}

		if (metadata.precedence > top_metadata.precedence) {
			break;
		}

		if (metadata.precedence == top_metadata.precedence && metadata.associativity == ASSOC_RIGHT) {
			break;
		}

		if (!push_item(rpn, op_top)) {
			return false;
		}

		pop(op_stack, NULL);
	}

	if (!push_item(op_stack, token)) {
		return false;
	}

	return true;
}

rpn_status convert_to_rpn(myarray *tokens, myarray *rpn) {
	myarray op_stack = {0};
	init(&op_stack);

	for (int i = 0; i <= tokens->top; ++i) {
		item token = tokens->data[i];
		token_metadata metadata = metadata_lookup(token.type);

		if (metadata.category == CATEGORY_OPERAND) {
			if (!push_item(rpn, token)) {
				return RPN_ERROR;
			}
			continue;
		}

		if (metadata.category == CATEGORY_DELIMITER) {
			if (!handle_delimiters(rpn, &op_stack, token)) {
				return RPN_ERROR;
			}
			continue;
		}

		if (metadata.category == CATEGORY_OPERATOR) {
			if (!handle_operators(rpn, &op_stack, token)) {
				return RPN_ERROR;
			}
			continue;
		}

	}

	item op_top;
	while (pop(&op_stack, &op_top)) {
		//if (op_top.type == TYPE_BRACE_OPEN) { // NOTE: technically: redundant since I have check_parentheses()
		//	return false;
		//}

		if (!push_item(rpn, op_top)) {
			return RPN_ERROR;
		}
	}

	return RPN_SUCCESS;
}

static evaluate_status apply_binary_operator(double lhs, double rhs, token_type op, double *result) {
	// TODO: Overflow checking
	switch (op) {
		case TYPE_PLUS:
			*result = lhs + rhs;
			break;
		case TYPE_MINUS:
			*result = lhs - rhs;
			break;
		case TYPE_MULT:
			*result = lhs * rhs;
			break;
		case TYPE_DIV:
			if (fabs(rhs) < EPSILON) {
				return EVALUATE_DIVISION_BY_ZERO;
			}
			*result = lhs / rhs;
			break;
		default:
			return EVALUATE_ERROR;
	}

	return EVALUATE_SUCCESS;
}

evaluate_status evaluate(myarray *rpn, double *value) {
	myarray num_stack = {0};
	init(&num_stack);

	for (int i = 0; i <= rpn->top; ++i) {
		item token = rpn->data[i];
		token_metadata metadata = metadata_lookup(token.type);

		if (token.type == TYPE_NUM) {
			if (!push_item(&num_stack, make_num(token.value.num))) {
				return EVALUATE_ERROR;
			}
			continue;
		}

		if (token.type == TYPE_NEGATE) {
			if (is_empty(&num_stack)) {
				return EVALUATE_ERROR;
			}

			num_stack.data[num_stack.top].value.num = -num_stack.data[num_stack.top].value.num;
		}
		//if (token.type == TYPE_POSITIVE) {
		//	num_stack.data[num_stack.top].value.num = num_stack.data[num_stack.top].value.num;
		//}

		if (metadata.arity == ARITY_BINARY) {
			if (num_stack.top < 1) {
				return EVALUATE_ERROR;
			}

			item operand_1;
			item operand_2;
			pop(&num_stack, &operand_1);
			pop(&num_stack, &operand_2);

			double result;
			evaluate_status es = apply_binary_operator(operand_2.value.num, operand_1.value.num, token.type, &result);
			if (es != EVALUATE_SUCCESS) {
				return es;
			}
			if (!push_item(&num_stack, make_num(result))) {
				return EVALUATE_ERROR;
			}
		}
	}

	if (num_stack.top != 0) {
		return EVALUATE_ERROR;
	}

	*value = num_stack.data[num_stack.top].value.num;
	return EVALUATE_SUCCESS;
}

// NOTE: ### Helper functions ###

typedef struct {
	token_type type;
	bool valid; // Needed to avoid issues like, if start of enum was TYPE_PLUS and I had [0..256] = { 0 } === { TYPE_PLUS }
} char_entry;

static const char_entry lookup[256] = { // 256 is important, so that every other entry is 0 initialized: [0..256] = { 0 } === { TYPE_NUM, false }
	['+'] = { TYPE_PLUS, true },
	['-'] = { TYPE_MINUS, true },
	['/'] = { TYPE_DIV, true },
	['*'] = { TYPE_MULT, true },
	['('] = { TYPE_BRACE_OPEN, true },
	[')'] = { TYPE_BRACE_CLOSED, true },
};

static bool char_lookup(char chr, token_type *type) {
	char_entry entry = lookup[(unsigned char)chr];

	if (!entry.valid) {
		return false;
	}

	*type = entry.type;
	return true;
}

static token_metadata metadata_lookup(token_type type) {
	token_metadata metadata = {
		.category = CATEGORY_INVALID,
		.arity = ARITY_NONE,
		.associativity = ASSOC_NONE,
		.precedence = 0
	};

	switch (type) {
		case TYPE_NUM:
		case TYPE_IDENTIFIER:
			metadata = (token_metadata){ .category = CATEGORY_OPERAND, .arity = ARITY_NONE, .associativity = ASSOC_NONE, .precedence = 0 };
			break;

		case TYPE_PLUS:
		case TYPE_MINUS:
			metadata = (token_metadata){ .category = CATEGORY_OPERATOR, .arity = ARITY_BINARY, .associativity = ASSOC_LEFT, .precedence = 1 };
			break;

		case TYPE_MULT:
		case TYPE_DIV:
			metadata = (token_metadata){ .category = CATEGORY_OPERATOR,  .arity = ARITY_BINARY, .associativity = ASSOC_LEFT, .precedence = 2 };
			break;

		case TYPE_NEGATE:
		case TYPE_POSITIVE:
			metadata = (token_metadata){  .category = CATEGORY_OPERATOR, .arity = ARITY_UNARY, .associativity = ASSOC_RIGHT, .precedence = 3 };
			break;

		case TYPE_BRACE_OPEN:
		case TYPE_BRACE_CLOSED:
			metadata = (token_metadata){  .category = CATEGORY_DELIMITER, .arity = ARITY_NONE, .associativity = ASSOC_NONE, .precedence = 0 };
			break;
		default:
			assert(00 && "INVALID TOKEN TYPE");
	}

	return metadata;
}

static item make_num(double num) {
	return (item){
		.type = TYPE_NUM,
		.value.num = num
	};
}

static item make_char(token_type type, char chr) {
	return (item){
		.type = type,
		.value.chr = chr
	};
}

// NOTE: ### Stack implementation ###

void init(myarray *ptr) {
	ptr->top = -1;
}

void clear(myarray *ptr) {
	ptr->top = -1; // TODO: now does the same thing, but will be relevant for dynamically allocated stack
}

bool is_empty(myarray *ptr) {
	return (ptr->top == -1);
}

bool is_full(myarray *ptr) {
	return (ptr->top == MAXLEN-1);
}

bool push_item(myarray *ptr, item token) {
	if (is_full(ptr)) {
		return false;
	}

	++ptr->top;
	ptr->data[ptr->top].type = token.type;

	if (token.type == TYPE_NUM) {
		ptr->data[ptr->top].value.num = token.value.num;
	}
	else {
		ptr->data[ptr->top].value.chr = token.value.chr;
	}

	return true;
}

bool pop(myarray *ptr, item *top) {
	if (is_empty(ptr)) {
		return false;
	}

	if (top != NULL) {
		*top = ptr->data[ptr->top];
	}
	--ptr->top;
	return true;
}

// WARNING: Graveyard 

//bool check_parentheses(const myarray *ptr) {
//	myarray braces_stack = {0};
//	init (&braces_stack);
//
//	for (int i = 0; i <= ptr->top; ++i) {
//		if (ptr->data[i].type == TYPE_BRACE_OPEN) {
//			push_char(&braces_stack, ptr->data[i].value.chr, TYPE_BRACE_OPEN);
//		}
//		else if (ptr->data[i].type == TYPE_BRACE_CLOSED && braces_stack.top >= 0) {
//			pop(&braces_stack, NULL);
//		}
//		else if (ptr->data[i].type == TYPE_BRACE_CLOSED && braces_stack.top == -1) {
//			return false;
//		}
//	}
//
//	return (braces_stack.top == -1);
//}

//char_lookup_table static const lookup[] = {
//	{ '+', TYPE_PLUS },
//	{ '-', TYPE_MINUS },
//	{ '/', TYPE_DIV }, 
//	{ '*', TYPE_MULT },
//	{ '(', TYPE_BRACE_OPEN },
//	{ ')', TYPE_BRACE_CLOSED },
//};
//
//bool char_lookup(char chr, token_type *type) {
//	int len = sizeof(lookup)/sizeof(lookup[0]);
//	for (int i = 0; i < len; ++i) {
//		if (chr == lookup[i].chr) {
//			*type = lookup[i].type;
//
//			return true;
//		}
//	}
//	return false;
//}

//bool push_num(myarray *ptr, double value) {
//	if (is_full(ptr)) {
//		return false;
//	}
//
//	++ptr->top;
//	ptr->data[ptr->top].type = TYPE_NUM;
//	ptr->data[ptr->top].value.num = value;
//
//	return true;
//}
//
//bool push_char(myarray *ptr, char chr, token_type type) {
//	if (is_full(ptr)) {
//		return false;
//	}
//
//	++ptr->top;
//	ptr->data[ptr->top].type = type;
//	ptr->data[ptr->top].value.chr = chr;
//
//	return true;
//}

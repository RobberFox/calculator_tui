#ifndef CALCULATOR_H
#define CALCULATOR_H

#define MAXLEN 100

typedef enum {
	TOKENIZE_SUCCESS = 0,
	TOKENIZE_EXCESSIVE_LETTERS,
	TOKENIZE_ILLEGAL_CHARACTERS,

	TOKENIZE_TOO_MANY_TOKENS
} tokenize_status;

typedef enum {
	PARSE_SUCCESS = 0,
	PARSE_UNBALANCED_PARENTHESES,
	PARSE_MALFORMED_TOKEN_INPUT,
} parse_status;

typedef enum {
	RPN_SUCCESS = 0,
	RPN_ERROR,
} rpn_status;

typedef enum {
	EVALUATE_SUCCESS = 0,
	EVALUATE_DIVISION_BY_ZERO,
	EVALUATE_ERROR,
} evaluate_status;

typedef enum {
    STAGE_TOKENIZER = 0,
    STAGE_PARSER,
	STAGE_RPN_CONVERTER,
    STAGE_EVALUATOR,
} error_stage;

typedef enum { 
	TYPE_NUM,
	TYPE_IDENTIFIER, // TODO: UNUSED YET

	TYPE_PLUS,
	TYPE_MINUS,
	TYPE_DIV,
	TYPE_MULT,

	TYPE_NEGATE,
	TYPE_POSITIVE,

	TYPE_BRACE_OPEN,
	TYPE_BRACE_CLOSED,
} token_type;

typedef union {
    double num;
    char chr;
} item_value;

typedef struct {
	token_type type;
	item_value value;
} item;

typedef struct {
	item data[MAXLEN];
	int top;
} myarray;

const char *handler(error_stage stage, unsigned int exit_code);

// Main logic:
tokenize_status tokenize(const char *expr, myarray *tokens);
parse_status check_parentheses(const myarray *ptr);
parse_status validate(myarray *ptr);
rpn_status convert_to_rpn(myarray *tokens, myarray *rpn);
evaluate_status evaluate(myarray *rpn, double *value);

// Array operations;
void init(myarray *ptr);
void clear(myarray *ptr);
bool is_empty(myarray *ptr);
bool is_full(myarray *ptr);

bool push_item(myarray *ptr, item token);
bool pop(myarray *ptr, item *top);

#endif

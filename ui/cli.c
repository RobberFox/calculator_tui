#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "../include/calculator.h"
#include "../include/cli.h"

int repl_run(void);

int repl_run(void) {
	char *input;
	myarray tokens = {0};
	myarray rpn = {0};

	init(&tokens);
	init(&rpn);

	while ((input = readline("> ")) != NULL) {
		if (*input) {
			add_history(input);
		}

		clear(&tokens);
		clear(&rpn);

		if (!strcmp(input, "exit")) {
			free(input);
			break;
		}

		tokenize_status ts = tokenize(input, &tokens);
		if (ts != TOKENIZE_SUCCESS) {
			printf("%s\n", handler(STAGE_TOKENIZER, ts)); 
			free(input);
			continue;
		}

		parse_status ps = check_parentheses(&tokens);
		if (ps != PARSE_SUCCESS) {
			printf("%s\n", handler(STAGE_PARSER, ps));
			free(input);
			continue;
		}

		ps = validate(&tokens);
		if (ps != PARSE_SUCCESS) {
			printf("%s\n", handler(STAGE_PARSER, ps));
			free(input);
			continue;
		}

		rpn_status rs = convert_to_rpn(&tokens, &rpn);
		if (rs != RPN_SUCCESS) {
			printf("%s\n", handler(STAGE_RPN_CONVERTER, rs));
			free(input);
			continue;
		}

		double answer;
		evaluate_status es = evaluate(&rpn, &answer);
		if (es != EVALUATE_SUCCESS) {
			printf("%s\n", handler(STAGE_EVALUATOR, es));
			free(input);
			continue;
		}
		else {
			printf("%f\n", answer);
		}

		free(input);
	}

	return EXIT_SUCCESS;
}

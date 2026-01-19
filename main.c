#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include <errno.h>


#define DA_INIT_CAP 256


#define da_reserve(da, expected_capacity)                                              \
    do {                                                                                   \
        if ((expected_capacity) > (da)->capacity) {                                        \
            if ((da)->capacity == 0) {                                                     \
                (da)->capacity = DA_INIT_CAP;                                          \
            }                                                                              \
            while ((expected_capacity) > (da)->capacity) {                                 \
                (da)->capacity *= 2;                                                       \
            }                                                                              \
            (da)->items = realloc((da)->items,(da)->capacity * sizeof(*(da)->items)); \
            assert((da)->items != NULL && "Buy more RAM lol");                         \
        }                                                                                  \
    } while (0)

// Append an item to a dynamic array
#define da_append(da, item)                \
    do {                                       \
        da_reserve((da), (da)->count + 1); \
        (da)->items[(da)->count++] = (item);   \
    } while (0)
		
#define da_free(t)           \
    do {                         \
        free((t)->items);        \
        (t)->items = NULL;       \
        (t)->count = 0;          \
        (t)->capacity = 0;       \
    } while (0)


typedef enum {
    TOKEN_NUMBER,
    TOKEN_OPERATOR,
	TOKEN_OPAREN,
	TOKEN_CPAREN,
	TOKEN_END,
	TOKEN_INVALID
} TokenType;


typedef struct {
    TokenType type;
    double  num;
    char   op;
    int    prec;
} Token;



typedef struct 
{
	Token *items;
	size_t count;
	size_t capacity;
}Tokens;


const char *next_token(const char *p, Token *out, TokenType prev_type)
{
    while (isspace((unsigned char)*p)) p++;

    if (*p == '\0') {
        out->type = TOKEN_END;
        return p;
    }

    // Number (let strtod handle sign)
    if (isdigit((unsigned char)*p) ||
        ((*p == '+' || *p == '-') &&
         (prev_type == TOKEN_OPERATOR ||
          prev_type == TOKEN_OPAREN ||
          prev_type == TOKEN_END)))
    {
        char *end;
        double value = strtod(p, &end);

        if (end != p) {
            out->type = TOKEN_NUMBER;
            out->num  = value;
            return end;
        }
    }

    // Operators
    if (*p == '+' || *p == '-' || *p == '*' || *p == '/') {
        out->type = TOKEN_OPERATOR;
        out->op   = *p;
        out->prec = (*p == '*' || *p == '/') ? 2 : 1;
        return p + 1;
    }

    if (*p == '(') {
        out->type = TOKEN_OPAREN;
        return p + 1;
    }

    if (*p == ')') {
        out->type = TOKEN_CPAREN;
        return p + 1;
    }

    out->type = TOKEN_INVALID;
    return p + 1;
}




int parse(char *expr, Tokens *tokens) 
{
    TokenType prev_type = TOKEN_END;
    const char *p = expr;
	int balance_paren = 1;

    while (1) {
        Token tok;
        p = next_token(p, &tok, prev_type);

        if (tok.type == TOKEN_END) break;

        if (tok.type == TOKEN_INVALID) {
            printf("INVALID TOKEN %c\n", *(p-1));
            return 0;
        }
		if(tok.type == TOKEN_OPAREN)
		{
			if(balance_paren)
			{
				balance_paren = 0;
			}
		}
			
		if(tok.type == TOKEN_CPAREN)
		{
			if(!balance_paren)
			{
				balance_paren = 1;
			}else
			{
				printf("Invalid Expression\n");
				return 0;	
			}
		}
        da_append(tokens, tok);
        prev_type = tok.type;
    }
	
	if(!balance_paren)
	{
		printf("Invalid Expression\n");
		return 0;
	}
	

    return 1;
}



double eval(Tokens *tokens, double *result)
{
	Tokens holding_stack = {0};
	
	Tokens output = {0};
	
	Tokens solve_stack = {0};
	
	for(size_t i = 0; i < tokens->count; ++i)
	{
		if(tokens->items[i].type == TOKEN_NUMBER)
		{
			Token curr_tok = tokens->items[i];
			da_append(&output, curr_tok);
		}
		if(tokens->items[i].type == TOKEN_OPERATOR)
		{
			Token curr_tok = tokens->items[i];
			if(holding_stack.count == 0 || (holding_stack.count > 0 && holding_stack.items[holding_stack.count-1].prec <= curr_tok.prec))
			{
				da_append(&holding_stack, curr_tok);
			}else
			{
				while(holding_stack.items[holding_stack.count-1].prec >= curr_tok.prec && holding_stack.count > 0)
				{
					Token curr_op = holding_stack.items[holding_stack.count-1];
					da_append(&output, curr_op);
					holding_stack.count--;					
				}
				da_append(&holding_stack, curr_tok);

			}
		}
		
		if(tokens->items[i].type == TOKEN_OPAREN)
		{
			Token curr_tok = tokens->items[i];
			da_append(&holding_stack, curr_tok);
		}
		
		if(tokens->items[i].type == TOKEN_CPAREN)
		{
			if(holding_stack.count == 0)
			{
				printf("Mismatched parentheses\n");
				return 0;	
			}
			while(holding_stack.items[holding_stack.count-1].type != TOKEN_OPAREN)
			{
				Token curr_op = holding_stack.items[holding_stack.count-1];
				da_append(&output, curr_op);
				holding_stack.count--;
			}
			if (holding_stack.count == 0) 
			{
				printf("Mismatched parentheses\n");
				return 0;
			}
			holding_stack.count--;
			
		}
	}
	
	while(holding_stack.count > 0)
	{
		Token curr_tok = holding_stack.items[holding_stack.count-1];
		da_append(&output, curr_tok);
		holding_stack.count--;	
	}
	
	for(size_t i = 0; i < output.count; ++i)
	{
		Token curr_tok = output.items[i];
		if(curr_tok.type == TOKEN_NUMBER)
		{
			da_append(&solve_stack, curr_tok);
		}
		
		if(curr_tok.type == TOKEN_OPERATOR)
		{
			double left;
			double right;
			Token result_tok = (Token){.type = TOKEN_NUMBER};
			if(solve_stack.count < 2)
			{
				printf("Invalid Expression\n");
				return 0;
			}
			switch(curr_tok.op)
			{
				case '+':
					right = solve_stack.items[solve_stack.count-1].num;
					left = solve_stack.items[solve_stack.count-2].num;
					result_tok.num = left + right;
					solve_stack.count -= 2;
					da_append(&solve_stack, result_tok);
					break;
				case '-':
					right = solve_stack.items[solve_stack.count-1].num;
					left = solve_stack.items[solve_stack.count-2].num;
					result_tok.num = left - right;
					solve_stack.count -= 2;
					da_append(&solve_stack, result_tok);
					break;
					
				case '*':
					right = solve_stack.items[solve_stack.count-1].num;
					left = solve_stack.items[solve_stack.count-2].num;
					result_tok.num = left * right;
					solve_stack.count -= 2;
					da_append(&solve_stack, result_tok);
					break;
				case '/':
					right = solve_stack.items[solve_stack.count-1].num;
					left = solve_stack.items[solve_stack.count-2].num;
					result_tok.num = left / right;
					solve_stack.count -= 2;
					da_append(&solve_stack, result_tok);
					break;
				default:
					break;
			}
		
		}
	}
	
	*result = solve_stack.items[solve_stack.count-1].num;
	da_free(&output);
	da_free(&holding_stack);
	da_free(&solve_stack);
	return 1;
	
}

int main()
{
	char buffer[1000];
	double result;
	Tokens tokens = {0};
	
	while(1)
	{
		printf(">> ");
		if (fgets(buffer, sizeof(buffer), stdin)) 
		{
			buffer[strcspn(buffer, "\n")] = '\0';
		}
		if (strcmp(buffer, "exit") == 0) break;
		if (!parse(buffer, &tokens)) return 1;
		if (!eval(&tokens, &result)) return 1;
		printf("%f\n", result);
		tokens.count = 0;
	}
	
	return 0;
}
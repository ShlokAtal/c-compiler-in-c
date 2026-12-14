#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_TOKENS 100

typedef struct
{
    char text[32];
} Token;

typedef struct
{
    char name[32];
    int return_value;
} FunctionNode;

Token tokens[MAX_TOKENS];
int pos = 0;

void tokenize(char source[])
{
    int count = 0;
    int i = 0;
    while(source[i] != '\0')
    {
        if(isspace(source[i]))
        {
            i = i + 1;
        }
        else if(isalnum(source[i]))
        {
            int length = 0;
            while(isalnum(source[i]))
            {
                tokens[count].text[length] = source[i];
                length = length + 1;
                i = i + 1;
            }
            tokens[count].text[length] = '\0';
            count = count + 1;
        }
        else
        {
            tokens[count].text[0] = source[i];
            tokens[count].text[1] = '\0';
            count = count + 1;
            i = i + 1;
        }
    }
}

int check(char expected[])
{
    if(strcmp(tokens[pos].text, expected) != 0)
    {
        printf("Parse error: expected %s but found %s\n", expected, tokens[pos].text);
        return 0;
    }
    pos = pos + 1;
    return 1;
}

int parse_function(FunctionNode *node)
{
    if(check("int") == 0)
    {
        return 0;
    }
    strcpy(node->name, tokens[pos].text);
    pos = pos + 1;
    if(check("(") == 0)
    {
        return 0;
    }
    if(check("void") == 0)
    {
        return 0;
    }
    if(check(")") == 0)
    {
        return 0;
    }
    if(check("{") == 0)
    {
        return 0;
    }
    if(check("return") == 0)
    {
        return 0;
    }
    node->return_value = atoi(tokens[pos].text);
    pos = pos + 1;
    if(check(";") == 0)
    {
        return 0;
    }
    if(check("}") == 0)
    {
        return 0;
    }
    return 1;
}

int main(void)
{
    char source[] = "int main(void) { return 42; }";
    FunctionNode function;
    tokenize(source);
    if(parse_function(&function) == 0)
    {
        return 1;
    }
    printf("Function name: %s\n", function.name);
    printf("Return value: %d\n", function.return_value);
    return 0;
}
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_SOURCE 10000
#define MAX_TOKENS (MAX_SOURCE + 1)
#define MAX_VARIABLES 64
#define FRAME_SIZE 256
#define MAX_MESSAGE 100

typedef struct
{
    char text[32];
    int line;
} Token;

Token tokens[MAX_TOKENS];
int pos = 0;
FILE *out;
int label_count = 0;
char variable_names[MAX_VARIABLES][32];
int variable_count = 0;
int scope_start = 0;
int stack_bytes = 0;

void fail(int line, char message[])
{
    printf("Line %d: %s\n", line, message);
    exit(1);
}

int is_name_start(char c)
{
    if (isalpha(c) || c == '_')
    {
        return 1;
    }
    return 0;
}

int is_word_char(char c)
{
    if (isalnum(c) || c == '_')
    {
        return 1;
    }
    return 0;
}

void tokenize(char source[])
{
    int count = 0;
    int i = 0;
    int length = 0;
    int line = 1;
    while (source[i] != '\0')
    {
        if (source[i] == '\n')
        {
            line = line + 1;
            i = i + 1;
        }
        else if (isspace(source[i]))
        {
            i = i + 1;
        }
        else if (is_word_char(source[i]))
        {
            tokens[count].line = line;
            length = 0;
            while (is_word_char(source[i]))
            {
                if (length >= 31)
                {
                    fail(line, "name or number is longer than 31 characters");
                }
                tokens[count].text[length] = source[i];
                length = length + 1;
                i = i + 1;
            }
            tokens[count].text[length] = '\0';
            count = count + 1;
        }
        else if (source[i + 1] == '=' && (source[i] == '=' || source[i] == '!' || source[i] == '<' || source[i] == '>'))
        {
            tokens[count].line = line;
            tokens[count].text[0] = source[i];
            tokens[count].text[1] = '=';
            tokens[count].text[2] = '\0';
            count = count + 1;
            i = i + 2;
        }
        else
        {
            tokens[count].line = line;
            tokens[count].text[0] = source[i];
            tokens[count].text[1] = '\0';
            count = count + 1;
            i = i + 1;
        }
    }
    tokens[count].line = line;
    tokens[count].text[0] = '\0';
}

void check(char expected[])
{
    char message[MAX_MESSAGE];
    if (strcmp(tokens[pos].text, expected) != 0)
    {
        sprintf(message, "expected %s but found %s", expected, tokens[pos].text);
        fail(tokens[pos].line, message);
    }
    pos = pos + 1;
}

int next_is(char expected[])
{
    if (strcmp(tokens[pos].text, expected) == 0)
    {
        return 1;
    }
    return 0;
}

int next_is_comparison(void)
{
    if (next_is("==") || next_is("!=") || next_is("<") || next_is(">") || next_is("<=") || next_is(">="))
    {
        return 1;
    }
    return 0;
}

int find_variable(char name[])
{
    int i = variable_count - 1;
    while (i >= 0)
    {
        if (strcmp(variable_names[i], name) == 0)
        {
            return i;
        }
        i = i - 1;
    }
    return -1;
}

int find_in_scope(char name[])
{
    int i = scope_start;
    while (i < variable_count)
    {
        if (strcmp(variable_names[i], name) == 0)
        {
            return 1;
        }
        i = i + 1;
    }
    return 0;
}

int add_variable(char name[])
{
    int slot = variable_count;
    if (slot >= MAX_VARIABLES)
    {
        fail(tokens[pos].line, "too many variables");
    }
    strcpy(variable_names[slot], name);
    variable_count = variable_count + 1;
    return slot;
}

int variable_offset(int slot)
{
    return -4 * (slot + 1);
}

int new_label(void)
{
    label_count = label_count + 1;
    return label_count;
}

char *arg_register32(int index)
{
    if (index == 0)
    {
        return "%ecx";
    }
    if (index == 1)
    {
        return "%edx";
    }
    if (index == 2)
    {
        return "%r8d";
    }
    return "%r9d";
}

void emit_push(void)
{
    fprintf(out, "    pushq %%rax\n");
    stack_bytes = stack_bytes + 8;
}

void emit_pop(char reg[])
{
    fprintf(out, "    popq %s\n", reg);
    stack_bytes = stack_bytes - 8;
}

void generate_epilogue(void)
{
    fprintf(out, "    movq %%rbp, %%rsp\n");
    fprintf(out, "    popq %%rbp\n");
    fprintf(out, "    ret\n");
}

void parse_expression(void);

int count_args(void)
{
    int i = pos;
    int depth = 0;
    int count = 1;
    if (strcmp(tokens[i].text, ")") == 0)
    {
        return 0;
    }
    while (tokens[i].text[0] != '\0')
    {
        if (strcmp(tokens[i].text, "(") == 0)
        {
            depth = depth + 1;
        }
        else if (strcmp(tokens[i].text, ")") == 0)
        {
            if (depth == 0)
            {
                return count;
            }
            depth = depth - 1;
        }
        else if (strcmp(tokens[i].text, ",") == 0 && depth == 0)
        {
            count = count + 1;
        }
        i = i + 1;
    }
    return count;
}

int outgoing_area(int count)
{
    int size = 32;
    if (count > 4)
    {
        size = 32 + 8 * (count - 4);
    }
    if (size % 16 != 0)
    {
        size = size + 8;
    }
    return size;
}

void parse_call(char name[])
{
    int count = 0;
    int area = 0;
    int k = 0;
    int i = 0;
    check("(");
    count = count_args();
    area = outgoing_area(count);
    if ((stack_bytes + area) % 16 != 0)
    {
        area = area + 8;
    }
    stack_bytes = stack_bytes + area;
    fprintf(out, "    subq $%d, %%rsp\n", area);
    while (k < count)
    {
        parse_expression();
        fprintf(out, "    movl %%eax, %d(%%rsp)\n", 8 * k);
        k = k + 1;
        if (k < count)
        {
            check(",");
        }
    }
    check(")");
    while (i < count && i < 4)
    {
        fprintf(out, "    movl %d(%%rsp), %s\n", 8 * i, arg_register32(i));
        i = i + 1;
    }
    fprintf(out, "    call %s\n", name);
    fprintf(out, "    addq $%d, %%rsp\n", area);
    stack_bytes = stack_bytes - area;
}

void parse_primary(void)
{
    char name[32];
    char message[MAX_MESSAGE];
    int slot = 0;
    int name_line = 0;
    if (next_is("("))
    {
        pos = pos + 1;
        parse_expression();
        check(")");
    }
    else if (next_is("-"))
    {
        pos = pos + 1;
        parse_primary();
        fprintf(out, "    negl %%eax\n");
    }
    else if (isdigit(tokens[pos].text[0]))
    {
        fprintf(out, "    movl $%s, %%eax\n", tokens[pos].text);
        pos = pos + 1;
    }
    else if (is_name_start(tokens[pos].text[0]))
    {
        strcpy(name, tokens[pos].text);
        name_line = tokens[pos].line;
        pos = pos + 1;
        if (next_is("("))
        {
            parse_call(name);
        }
        else
        {
            slot = find_variable(name);
            if (slot < 0)
            {
                sprintf(message, "unknown variable %s", name);
                fail(name_line, message);
            }
            fprintf(out, "    movl %d(%%rbp), %%eax\n", variable_offset(slot));
        }
    }
    else if (tokens[pos].text[0] == '\0')
    {
        fail(tokens[pos].line, "unexpected end of file");
    }
    else
    {
        sprintf(message, "unexpected %s", tokens[pos].text);
        fail(tokens[pos].line, message);
    }
}

void parse_term(void)
{
    char op = ' ';
    parse_primary();
    while (next_is("*") || next_is("/") || next_is("%"))
    {
        op = tokens[pos].text[0];
        pos = pos + 1;
        emit_push();
        parse_primary();
        fprintf(out, "    movl %%eax, %%ecx\n");
        emit_pop("%rax");
        if (op == '*')
        {
            fprintf(out, "    imull %%ecx, %%eax\n");
        }
        else if (op == '/')
        {
            fprintf(out, "    cltd\n");
            fprintf(out, "    idivl %%ecx\n");
        }
        else
        {
            fprintf(out, "    cltd\n");
            fprintf(out, "    idivl %%ecx\n");
            fprintf(out, "    movl %%edx, %%eax\n");
        }
    }
}

void parse_additive(void)
{
    int is_add = 0;
    parse_term();
    while (next_is("+") || next_is("-"))
    {
        is_add = next_is("+");
        pos = pos + 1;
        emit_push();
        parse_term();
        fprintf(out, "    movl %%eax, %%ecx\n");
        emit_pop("%rax");
        if (is_add)
        {
            fprintf(out, "    addl %%ecx, %%eax\n");
        }
        else
        {
            fprintf(out, "    subl %%ecx, %%eax\n");
        }
    }
}

void parse_comparison(void)
{
    char op[4];
    parse_additive();
    while (next_is_comparison())
    {
        strcpy(op, tokens[pos].text);
        pos = pos + 1;
        emit_push();
        parse_additive();
        fprintf(out, "    movl %%eax, %%ecx\n");
        emit_pop("%rax");
        fprintf(out, "    cmpl %%ecx, %%eax\n");
        if (strcmp(op, "==") == 0)
        {
            fprintf(out, "    sete %%al\n");
        }
        else if (strcmp(op, "!=") == 0)
        {
            fprintf(out, "    setne %%al\n");
        }
        else if (strcmp(op, "<") == 0)
        {
            fprintf(out, "    setl %%al\n");
        }
        else if (strcmp(op, ">") == 0)
        {
            fprintf(out, "    setg %%al\n");
        }
        else if (strcmp(op, "<=") == 0)
        {
            fprintf(out, "    setle %%al\n");
        }
        else
        {
            fprintf(out, "    setge %%al\n");
        }
        fprintf(out, "    movzbl %%al, %%eax\n");
    }
}

void parse_expression(void)
{
    parse_comparison();
}

void parse_statement(void)
{
    char message[MAX_MESSAGE];
    int slot = 0;
    int else_label = 0;
    int end_label = 0;
    int start_label = 0;
    if (next_is("{"))
    {
        int saved_count = variable_count;
        int saved_scope = scope_start;
        pos = pos + 1;
        scope_start = variable_count;
        while (next_is("}") == 0)
        {
            parse_statement();
        }
        check("}");
        variable_count = saved_count;
        scope_start = saved_scope;
    }
    else if (next_is("int"))
    {
        pos = pos + 1;
        if (find_in_scope(tokens[pos].text))
        {
            sprintf(message, "%s is already declared", tokens[pos].text);
            fail(tokens[pos].line, message);
        }
        slot = add_variable(tokens[pos].text);
        pos = pos + 1;
        if (next_is("="))
        {
            pos = pos + 1;
            parse_expression();
            fprintf(out, "    movl %%eax, %d(%%rbp)\n", variable_offset(slot));
        }
        check(";");
    }
    else if (next_is("return"))
    {
        pos = pos + 1;
        parse_expression();
        check(";");
        generate_epilogue();
    }
    else if (next_is("if"))
    {
        pos = pos + 1;
        check("(");
        parse_expression();
        check(")");
        else_label = new_label();
        end_label = new_label();
        fprintf(out, "    cmpl $0, %%eax\n");
        fprintf(out, "    je .L%d\n", else_label);
        parse_statement();
        if (next_is("else"))
        {
            pos = pos + 1;
            fprintf(out, "    jmp .L%d\n", end_label);
            fprintf(out, ".L%d:\n", else_label);
            parse_statement();
            fprintf(out, ".L%d:\n", end_label);
        }
        else
        {
            fprintf(out, ".L%d:\n", else_label);
        }
    }
    else if (next_is("while"))
    {
        pos = pos + 1;
        start_label = new_label();
        end_label = new_label();
        fprintf(out, ".L%d:\n", start_label);
        check("(");
        parse_expression();
        check(")");
        fprintf(out, "    cmpl $0, %%eax\n");
        fprintf(out, "    je .L%d\n", end_label);
        parse_statement();
        fprintf(out, "    jmp .L%d\n", start_label);
        fprintf(out, ".L%d:\n", end_label);
    }
    else if (is_name_start(tokens[pos].text[0]) && strcmp(tokens[pos + 1].text, "=") == 0)
    {
        slot = find_variable(tokens[pos].text);
        if (slot < 0)
        {
            sprintf(message, "unknown variable %s", tokens[pos].text);
            fail(tokens[pos].line, message);
        }
        pos = pos + 2;
        parse_expression();
        fprintf(out, "    movl %%eax, %d(%%rbp)\n", variable_offset(slot));
        check(";");
    }
    else
    {
        parse_expression();
        check(";");
    }
}

void parse_function(void)
{
    char name[32];
    int param_count = 0;
    int i = 0;
    variable_count = 0;
    scope_start = 0;
    stack_bytes = 0;
    check("int");
    strcpy(name, tokens[pos].text);
    pos = pos + 1;
    check("(");
    if (next_is("void"))
    {
        pos = pos + 1;
    }
    while (next_is(")") == 0)
    {
        check("int");
        add_variable(tokens[pos].text);
        pos = pos + 1;
        param_count = param_count + 1;
        if (next_is(","))
        {
            pos = pos + 1;
        }
    }
    check(")");
    fprintf(out, "    .text\n");
    fprintf(out, "    .globl %s\n", name);
    fprintf(out, "%s:\n", name);
    fprintf(out, "    pushq %%rbp\n");
    fprintf(out, "    movq %%rsp, %%rbp\n");
    fprintf(out, "    subq $%d, %%rsp\n", FRAME_SIZE);
    while (i < param_count)
    {
        if (i < 4)
        {
            fprintf(out, "    movl %s, %d(%%rbp)\n", arg_register32(i), variable_offset(i));
        }
        else
        {
            fprintf(out, "    movl %d(%%rbp), %%eax\n", 48 + 8 * (i - 4));
            fprintf(out, "    movl %%eax, %d(%%rbp)\n", variable_offset(i));
        }
        i = i + 1;
    }
    check("{");
    while (next_is("}") == 0)
    {
        parse_statement();
    }
    check("}");
    generate_epilogue();
}

int main(int argc, char *argv[])
{
    char source[MAX_SOURCE];
    FILE *input = NULL;
    int c = 0;
    int length = 0;
    if (argc < 2)
    {
        printf("Usage: compiler.exe file.c\n");
        return 1;
    }
    input = fopen(argv[1], "r");
    if (input == NULL)
    {
        printf("Error: cannot open %s\n", argv[1]);
        return 1;
    }
    c = fgetc(input);
    while (c != EOF)
    {
        if (length >= MAX_SOURCE - 1)
        {
            printf("Error: the source file is longer than %d characters\n", MAX_SOURCE - 1);
            return 1;
        }
        source[length] = c;
        length = length + 1;
        c = fgetc(input);
    }
    source[length] = '\0';
    fclose(input);
    out = fopen("out.s", "w");
    tokenize(source);
    while (tokens[pos].text[0] != '\0')
    {
        parse_function();
    }
    fclose(out);
    printf("Wrote out.s\n");
    return 0;
}
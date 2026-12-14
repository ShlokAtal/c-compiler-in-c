#include <stdio.h>
#include <ctype.h>

void print_range(char text[], int start, int end)
{
    int k = start;
    printf("[");
    while (k < end)
    {
        printf("%c", text[k]);
        k = k + 1;
    }
    printf("]\n");
}

int main(void)
{
    char source[] = "int main(void) { return 42; }";
    int i = 0;

    while (source[i] != '\0')
    {
        if (isspace(source[i]))
        {
            i = i + 1;
        }
        else if (isalpha(source[i]))
        {
            int start = i;
            while (isalpha(source[i]))
            {
                i = i + 1;
            }
            print_range(source, start, i);
        }
        else if (isdigit(source[i]))
        {
            int start = i;
            while (isdigit(source[i]))
            {
                i = i + 1;
            }
            print_range(source, start, i);
        }
        else
        {
            print_range(source, i, i + 1);
            i = i + 1;
        }
    }
    return 0;
}
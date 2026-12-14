int add_two(int a, int b)
{
    return a + b;
}

int main(void)
{
    int x = 3;
    int total = 0;
    int i = 0;
    while (i < 5)
    {
        total = total + add_two(x, i);
        i = i + 1;
    }
    if (total > 20)
        return total - 20;
    else
        return 0;
}
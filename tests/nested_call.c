int add(int a, int b)
{
    return a + b;
}

int main(void)
{
    return 1 + add(add(2, 3), 4);
}
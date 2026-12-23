int main(void)
{
    volatile unsigned long a = 10;
    volatile unsigned long b = 20;
    volatile unsigned long c = a + b;

    return (int)c;
}

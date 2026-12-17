#include "main.h"

/**
 * _check_prime - checks if a number is divisible by any integer from i up
 * @n: the number to check
 * @i: the current divisor being tested
 *
 * Return: 1 if prime, 0 otherwise
 */
int _check_prime(int n, int i)
{
	if (i * i > n)
		return (1);
	if (n % i == 0)
		return (0);

	return (_check_prime(n, i + 1));
}

/**
 * is_prime_number - determines if an integer is a prime number
 * @n: the integer to evaluate
 *
 * Return: 1 if n is a prime number, 0 otherwise
 */
int is_prime_number(int n)
{
	if (n <= 1)
		return (0);

	return (_check_prime(n, 2));
}

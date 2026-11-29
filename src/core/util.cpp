#include "util.h"
#include <iostream>
#include <iomanip>
using namespace std;

// Primitive helper utilities, clamping, and screen control
int clampInt(int val, int minVal, int maxVal) 
{
    if (val < minVal) 
    {
        return minVal;
    }
    if (val > maxVal) 
    {
        return maxVal;
    }
    return val;
}
bool stringEquals(const char* a, const char* b)
{
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i])
    {
        i++;
    }
    return a[i] == b[i];
}
void printHeader(const char* title)
{
    for (int i = 0; i < 100; i++) 
    {
    cout << "=";
    }
    cout << endl;
    cout << setw(50) << title << endl;
    for (int i = 0; i < 100; i++) 
    {
    cout << "=";
    }
    cout << endl;
}

void clearScreen()
{
    cout << "\033[3J\033[2J\033[H";
}

void trimWhitespace(char* str)
{
    int length = 0;
    while (str[length] != '\0')
    {
        length++;
    }
    while (length > 0 && str[length - 1] <= ' ')
    {
        str[--length] = '\0';
    }
}
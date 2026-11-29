#include "util.h"
#include <cstring>
#include <iostream>
using namespace std;

int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char *str);
bool stringEquals(const char *a, const char *b);
void printHeader(const char *title);
void clearScreen();
// Primitive helper utilities, clamping, and screen control
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
        return minVal;
    if (val > maxVal)
        return maxVal;
    return val;
}
void trimWhitespace(char *str)
{
    int len = strlen(str);
    while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t' || str[len - 1] == '\n' || str[len - 1] == '\r'))
    {
        str[len - 1] = '\0';
        len--;
    }
}
bool stringEquals(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (*a != *b)
            return false;
        a++;
        b++;
    }
    return *a == *b;
}
void printHeader(const char *title)
{
    cout << "====================" << endl;
    cout << title << endl;
    cout << "====================" << endl;
}
void clearScreen()
{
    for (int i = 0; i < 50; ++i)
    {
        cout << endl;
    }
}
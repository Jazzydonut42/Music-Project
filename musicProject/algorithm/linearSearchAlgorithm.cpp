#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>

using namespace std;

int linearSearch(const vector<string>& strings, string search)
{
    for(int i = 0;i<strings.size();i++)//loop through strings
    {
        if(strings[i] == search)//if strings[i] matches search than return i
        {
            return i;   
        }
    }

    return -1;//if not found
}

//used to determine if a song is present in a list, whether in library, a playlist, or otherwise
int main()
{
    string search;//searched for string
vector<string> strings = {
"qJ7j","o0m","ZpA","tYx","b2Q","Lk9","HhF","aP3","mW8","sVn",
"Xc4","RrT","uE1","dB6","Kf5","gN2","YyZ","vU0","JjL","pOq",
"wS7","Cz8","TtM","eD9","FfG","hH3","nK4","QqP","iI6","Bv1",
"lL0","M3x","rR2","A1c","kK7","Uu5","Pp9","S4d","E8b","Vv6",
"yY3","Gg0","Ww2","Nn4","xX8","D1f","cC5","O7h","fF9","Z2j",
"pP1","tT3","mM6","bB8","sS0","L4k","H7l","aA9","oO2","uU5",
"J3n","wW8","R6q","dD0","Kk1","gG4","Yy7","vV9","jJ2","B5r",
"lL6","M8s","rR0","A3t","kK5","Uu7","Pp8","S1u","E4v","Vv9",
"yY0","Gg2","Ww3","Nn5","xX7","D9w","cC1","O4x","fF6","Z8y",
"pP0","tT2","mM4","bB6","sS8","L0z","H2a","aA3","oO5","uU7",
"J9b","wW1","R3c","dD4","Kk6","gG8","Yy9","vV0","jJ1","B2d",
"lL3","M4e","rR5","A6f","kK7","Uu8","Pp9","S0g","E1h","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8i","cC9","O0j","fF1","Z2k",
"pP3","tT4","mM5","bB6","sS7","L8l","H9m","aA0","oO1","uU2",
"J3n","wW4","R5o","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2p",
"lL3","M4q","rR5","A6r","kK7","Uu8","Pp9","S0s","E1t","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8u","cC9","O0v","fF1","Z2w",
"pP3","tT4","mM5","bB6","sS7","L8x","H9y","aA0","oO1","uU2",
"J3z","wW4","R5A","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2B",
"lL3","M4C","rR5","A6D","kK7","Uu8","Pp9","S0E","E1F","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8G","cC9","O0H","fF1","Z2I",
"pP3","tT4","mM5","bB6","sS7","L8J","H9K","aA0","oO1","uU2",
"J3L","wW4","R5M","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2N",
"lL3","M4O","rR5","A6P","kK7","Uu8","Pp9","S0Q","E1R","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8S","cC9","O0T","fF1","Z2U",
"pP3","tT4","mM5","bB6","sS7","L8V","H9W","aA0","oO1","uU2",
"J3X","wW4","R5Y","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2Z",
"lL3","M4a","rR5","A6b","kK7","Uu8","Pp9","S0c","E1d","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8e","cC9","O0f","fF1","Z2g",
"pP3","tT4","mM5","bB6","sS7","L8h","H9i","aA0","oO1","uU2",
"J3j","wW4","R5k","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2l",
"lL3","M4m","rR5","A6n","kK7","Uu8","Pp9","S0o","E1p","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8q","cC9","O0r","fF1","Z2s",
"pP3","tT4","mM5","bB6","sS7","L8t","H9u","aA0","oO1","uU2",
"J3v","wW4","R5w","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2x",
"lL3","M4y","rR5","A6z","kK7","Uu8","Pp9","S0A","E1B","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8C","cC9","O0D","fF1","Z2E",
"pP3","tT4","mM5","bB6","sS7","L8F","H9G","aA0","oO1","uU2",
"J3H","wW4","R5I","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2J",
"lL3","M4K","rR5","A6L","kK7","Uu8","Pp9","S0M","E1N","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8O","cC9","O0P","fF1","Z2Q",
"pP3","tT4","mM5","bB6","sS7","L8R","H9S","aA0","oO1","uU2",
"J3T","wW4","R5U","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2V",
"lL3","M4W","rR5","A6X","kK7","Uu8","Pp9","S0Y","E1Z","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8a","cC9","O0b","fF1","Z2c",
"pP3","tT4","mM5","bB6","sS7","L8d","H9e","aA0","oO1","uU2",
"J3f","wW4","R5g","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2h",
"lL3","M4i","rR5","A6j","kK7","Uu8","Pp9","S0k","E1l","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8m","cC9","O0n","fF1","Z2o",
"pP3","tT4","mM5","bB6","sS7","L8p","H9q","aA0","oO1","uU2",
"J3r","wW4","R5s","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2t",
"lL3","M4u","rR5","A6v","kK7","Uu8","Pp9","S0w","E1x","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8y","cC9","O0z","fF1","Z2A",
"pP3","tT4","mM5","bB6","sS7","L8B","H9C","aA0","oO1","uU2",
"J3D","wW4","R5E","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2F",
"lL3","M4G","rR5","A6H","kK7","Uu8","Pp9","S0I","E1J","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8K","cC9","O0L","fF1","Z2M",
"pP3","tT4","mM5","bB6","sS7","L8N","H9O","aA0","oO1","uU2",
"J3P","wW4","R5Q","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2R",
"lL3","M4S","rR5","A6T","kK7","Uu8","Pp9","S0U","E1V","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8W","cC9","O0X","fF1","Z2Y",
"pP3","tT4","mM5","bB6","sS7","L8Z","H9a","aA0","oO1","uU2",
"J3b","wW4","R5c","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2d",
"lL3","M4e","rR5","A6f","kK7","Uu8","Pp9","S0g","E1h","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8i","cC9","O0j","fF1","Z2k",
"pP3","tT4","mM5","bB6","sS7","L8l","H9m","aA0","oO1","uU2",
"J3n","wW4","R5o","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2p",
"lL3","M4q","rR5","A6r","kK7","Uu8","Pp9","S0s","E1t","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8u","cC9","O0v","fF1","Z2w",
"pP3","tT4","mM5","bB6","sS7","L8x","H9y","aA0","oO1","uU2",
"J3z","wW4","R5A","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2B",
"lL3","M4C","rR5","A6D","kK7","Uu8","Pp9","S0E","E1F","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8G","cC9","O0H","fF1","Z2I",
"pP3","tT4","mM5","bB6","sS7","L8J","H9K","aA0","oO1","uU2",
"J3L","wW4","R5M","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2N",
"lL3","M4O","rR5","A6P","kK7","Uu8","Pp9","S0Q","E1R","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8S","cC9","O0T","fF1","Z2U",
"pP3","tT4","mM5","bB6","sS7","L8V","H9W","aA0","oO1","uU2",
"J3X","wW4","R5Y","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2Z",
"lL3","M4a","rR5","A6b","kK7","Uu8","Pp9","S0c","E1d","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8e","cC9","O0f","fF1","Z2g",
"pP3","tT4","mM5","bB6","sS7","L8h","H9i","aA0","oO1","uU2",
"J3j","wW4","R5k","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2l",
"lL3","M4m","rR5","A6n","kK7","Uu8","Pp9","S0o","E1p","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8q","cC9","O0r","fF1","Z2s",
"pP3","tT4","mM5","bB6","sS7","L8t","H9u","aA0","oO1","uU2",
"J3v","wW4","R5w","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2x",
"lL3","M4y","rR5","A6z","kK7","Uu8","Pp9","S0A","E1B","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8C","cC9","O0D","fF1","Z2E",
"pP3","tT4","mM5","bB6","sS7","L8F","H9G","aA0","oO1","uU2",
"J3H","wW4","R5I","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2J",
"lL3","M4K","rR5","A6L","kK7","Uu8","Pp9","S0M","E1N","Vv2",
"yY3","Gg4","Ww5","Nn6","xX7","D8O","cC9","O0P","fF1","Z2Q",
"pP3","tT4","mM5","bB6","sS7","L8R","H9S","aA0","oO1","uU2",
"J3T","wW4","R5U","dD6","Kk7","gG8","Yy9","vV0","jJ1","B2V",
"lL3","M4W","rR5","A6X","kK7","Uu8","Pp9"};//potential strings to search for

    sort(strings.begin(),strings.end());//sort strings, O(nlogn)

    cout << "enter string to search" << endl;
    getline(cin,search);//input search string

    auto start = chrono::high_resolution_clock::now();

    int index = linearSearch(strings,search);//binary search for search in strings,O(logn)

    auto end = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::nanoseconds>(end - start).count();

    //if search is found
    if(index != -1)
    {
        cout << strings[index] << " was found" << endl;
    }
    else
    {
        cout << "not found" << endl;//display nothing
    }

    cout << "duration: " << duration;

    return 0;
}
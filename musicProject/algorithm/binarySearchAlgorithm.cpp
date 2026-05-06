#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>

using namespace std;

int binarySearch(const vector<string>& strings, int lowBound, int highBound, string search)
{
    while(lowBound <= highBound)
    {
        int mid = lowBound + (highBound - lowBound) / 2;//center of strings

        if(strings[mid] == search)//if search is mid
        {
            return mid;
        }

        if(strings[mid] < search)//if search is present it is right of mid
        {
            lowBound = mid + 1;
        }
        else//strings[mid] >= search, if search is present it is left of mid
        {
            highBound = mid - 1;
        }
    }

    return -1;//if not found
}

//used to determine if a song is present in a list, whether in library, a playlist, or otherwise
int main()
{
    string search;//searched for string
vector<string> strings = {
    "apple","banana","cherry","date","elderberry",
};//potential strings to search for

    sort(strings.begin(),strings.end());//sort strings, O(nlogn)

    cout << "enter string to search" << endl;
    getline(cin,search);//input search string

    auto start = chrono::high_resolution_clock::now();

    int index = binarySearch(strings,0,strings.size()-1,search);//binary search for search in strings,O(logn)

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
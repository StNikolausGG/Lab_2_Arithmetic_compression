#include <iostream>
#include <fstream>
#include <map>

using namespace std;

void Arif_encode(char* infile, char* outfile);
void Arif_decode(char* infile, char* outfile);


int main() {
	char one[] = "C:\\Users\\kolya\\Desktop\\test.txt";
	char two[] = "blabla";
	Arif_encode(one, two);
}

void Arif_encode(char* infile, char* outfile) {
	fstream in;
	in.open(infile);
	if (in.is_open()) {
		map<char, int>freq;
		char c;
		while (in.get(c)) {
			freq[c]++;
		}
		
		if (freq.size() == 0) return;

		map<char, pair<int, int>>new_freq;
		map<char, int>::iterator i;
		int cnt = 0;
		for (i = freq.begin(); i != freq.end(); i++) {
			new_freq[i->first] = pair(cnt, cnt + i->second);
			cnt = cnt + i->second;
		}
		//map<char, pair<int,int>>::iterator j;
		//for (j = new_freq.begin(); j != new_freq.end(); j++) {
		//	cout << j->first << ": [" << j->second.first << "-" << j->second.second << "]" << endl;
		//}
	}
	else {
		cout << "Something went wrong...";
		return;
	}
}

void Arif_decode(char* infile, char* outfile) {

}
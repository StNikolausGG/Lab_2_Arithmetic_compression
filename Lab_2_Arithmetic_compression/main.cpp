#include <iostream>
#include <fstream>
#include <map>
#include <limits>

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
	map<char, int>freq;
	in.open(infile);
	if (in.is_open()) {
		
		char c;
		while (in.get(c)) {
			freq[c]++;
		}
		in.close();
		if (freq.size() == 0) return;
		c = EOF;
		freq[c] = 1;
	}
	else {
		cout << "Something went wrong...";
		return;
	}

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

	unsigned long low = 0;
	unsigned long high = ULONG_MAX;
	int bits = 0;

	in.open(infile);
	char c;
	while (in.get(c)) {
		unsigned long sym_low = new_freq[c].first;
		unsigned long sym_high = new_freq[c].second;
		unsigned long range = high - low + 1;
		high = low + (unsigned long)((unsigned long long)range * sym_high / cnt) - 1;
		low = low + (unsigned long)((unsigned long long)range * sym_low / cnt);
	}
}

void Arif_decode(char* infile, char* outfile) {

}
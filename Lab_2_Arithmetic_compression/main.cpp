#include <iostream>
#include <fstream>
#include <map>
#include <limits>
#include <ctime>

using namespace std;

void Arif_encode(char* infile, char* outfile);
void Arif_decode(char* infile, char* outfile);
void write_bit(int bit);

fstream in;
fstream out;


int main() {
	char one[] = "C:\\Users\\kolya\\Desktop\\test.txt";
	char two[] = "C:\\Users\\kolya\\Desktop\\out.bin";
	Arif_encode(one, two);
}

void Arif_encode(char* infile, char* outfile) {
	//Читаем файл
	in.open(infile, ios::in | ios::binary);
	if (!in.is_open()) {
		cout << "Something went wrong...\n";
		return;
	}
	//Составляем таблицу частот
	map<unsigned char, long> freq;
	long file_len = 0;
	char ch;
	while (in.get(ch)) {
		freq[(unsigned char)ch]++;
		file_len++;
	}
	in.close();

	out.open(outfile, ios::out | ios::binary);
	if (!out.is_open()) {
		cout << "Cannot open output file...\n";
		return;
	}

	//Записываем таблицу в файл
	out.write((const char*)&file_len, sizeof(file_len));
	int unique_chars = (int)freq.size();
	out.write((const char*)&unique_chars, sizeof(unique_chars));
	
	map<unsigned char, long>::iterator i;
	map<unsigned char, pair<long, long> > ranges;
	long total = 0;
	for (i = freq.begin(); i != freq.end(); ++i) {
		ranges[i->first] = make_pair(total, total + i->second);
		total += i->second;
	}

	
}

void Arif_decode(char* infile, char* outfile) {

}
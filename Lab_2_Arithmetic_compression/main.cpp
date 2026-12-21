#include <iostream>
#include <fstream>
#include <map>
#include <limits>
#include <ctime>

using namespace std;

void Arif_encode(char* infile, char* outfile);
void Arif_decode(char* infile, char* outfile);
long long get_file_size(char* filename);
void write_bit(int bit);
int read_bit();

fstream in;
fstream out;

unsigned char bit_buffer = 0;
int bits_in_buffer = 0;

unsigned char read_buffer = 0;
int read_bits_left = 0;

int main() {
	cout << "Write path to your file: ";
	char file_in[256];
	cin >> file_in;
	cout << "Write path to your result file: ";
	char file_out[256];
	cin >> file_out;
	system("cls");
	cout << "Your input file: " << file_in << endl;
	cout << "Your output file: " << file_out << endl;
	cout << "Write mode (1 - encode, 2 - decode, else - exit): ";
	int mode = 0;
	cin >> mode;
	clock_t start;
	clock_t end;
	switch (mode) {
	case 1: {
			start = clock();
			Arif_encode(file_in, file_out);
			end = clock();
			cout << "Encode time: " << (double)(end - start) / CLOCKS_PER_SEC << " s\n";
			long long in_size = get_file_size(file_in);
			long long out_size = get_file_size(file_out);
			if (in_size > 0 && out_size >= 0) {
				double ratio = (double)(in_size) / (double)(out_size);
				cout << "Input size:  " << in_size << " bytes\n";
				cout << "Output size: " << out_size << " bytes\n";
				cout << "Compression ratio (in/out): " << ratio << "\n";
			}
		}
		break;
	case 2:
		start = clock();
		Arif_decode(file_in, file_out);
		end = clock();
		cout << "Decode time: " << (double)(end - start) / CLOCKS_PER_SEC << " s\n";
		break;
	default: exit(0);
	}

	return 0;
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
	if (file_len == 0) {
		out.close();
		return;
	}

	out.open(outfile, ios::out | ios::binary);
	if (!out.is_open()) {
		cout << "Cannot open output file...\n";
		return;
	}

	//Записываем таблицу в файл
	out.write((const char*)&file_len, sizeof(file_len));
	int unique_chars = (int)freq.size();
	out.write((const char*)&unique_chars, sizeof(unique_chars));
	map<unsigned char, long>::iterator it;
	for (it = freq.begin(); it != freq.end(); ++it) {
		unsigned char sym = it->first;
		long f = it->second;
		out.write((const char*)&sym, sizeof(sym));
		out.write((const char*)&f, sizeof(f));
	}
	
	//Заполняем таблицу (символ - диапазон)
	map<unsigned char, long>::iterator i;
	map<unsigned char, pair<long, long> > ranges;
	long total = 0;
	for (i = freq.begin(); i != freq.end(); ++i) {
		ranges[i->first] = make_pair(total, total + i->second);
		total += i->second;
	}

	//Вводим константы для определения промежутков целочисленного кодирования
	const unsigned long MAX_VAL = 0xFFFFFFFFUL;
	const unsigned long HALF = 0x80000000UL;
	const unsigned long QUARTER = 0x40000000UL;
	const unsigned long THREE_Q = 0xC0000000UL;
	//Устанавливаем границы целочисленного диапазона
	unsigned long low = 0;
	unsigned long high = MAX_VAL;
	long bits = 0;

	bit_buffer = 0;
	bits_in_buffer = 0;

	//Читаем файл
	in.open(infile, ios::in | ios::binary);
	while (in.get(ch)) {
		//Считываем символ и ставим ему в соответствие диапазон частоты
		unsigned char sym = (unsigned char)ch;
		long sym_low = ranges[sym].first;
		long sym_high = ranges[sym].second;
		//Масштабируем диапазон на целочесленный промежуток
		unsigned long long range = (unsigned long long)high - low + 1;
		high = low + (unsigned long)(range * (unsigned long long)sym_high / (unsigned long long)total) - 1;
		low = low + (unsigned long)(range * (unsigned long long)sym_low / (unsigned long long)total);

		while (true) {
			//Весь интервал лежит в левой части целочисленного промежутка
			//значит старший бит 0, остальные биты инвертируем, т.е. 1
			if (high < HALF) {
				write_bit(0);
				while (bits > 0) {
					write_bit(1);
					bits--;
				}
			}
			//Весь интервал лежит в правой части целочисленного промежутка
			//значит старший бит 1, остальные биты инвертируем, т.е. 0
			else if (low >= HALF) {
				write_bit(1);
				while (bits > 0) {
					write_bit(0);
					bits--;
				}
				low -= HALF;
				high -= HALF;
			}
			//Левая граница интервала меньше середины целочисленного диапазона, но
			//правая граница интервала больше середины целочисленного диапазона, т.е.
			//наш интервал посередине, пока что не знаем старший бит. Увеличиваем bits
			//и сдвигаем на четверть влево интервал
			else if (low >= QUARTER && high < THREE_Q) {
				bits++;
				low -= QUARTER;
				high -= QUARTER;
			}
			else {
				break;
			}
			//Растягиваем интервал
			low <<= 1; //low умножили на 2
			high = (high << 1) | 1; //high умножили на 2 и ставим в младший бит 1
		}
	}
	in.close();
	
	//Выбираем, куда записывать хвост
	bits++;
	if (low < QUARTER) {
		write_bit(0);
		while (bits > 0) {
			write_bit(1);
			bits--;
		}
	}
	else {
		write_bit(1);
		while (bits > 0) {
			write_bit(0);
			bits--;
		}
	}
	
	//Оставшиеся биты из буфера записываем в файл
	if (bits_in_buffer > 0) {
		bit_buffer <<= (8 - bits_in_buffer);
		out.put((char)bit_buffer);
		bit_buffer = 0;
		bits_in_buffer = 0;
	}

	out.close();

}

void Arif_decode(char* infile, char* outfile) {
	//Открываем файл
	in.open(infile, ios::in | ios::binary);
	if (!in.is_open()) {
		cout << "Something went wrong...";
		return;
	}

	//Читаем длину исходного файла и таблицу частот
	long file_len = 0;
	int unique_chars = 0;
	in.read((char*)&file_len, sizeof(file_len));
	in.read((char*)&unique_chars, sizeof(unique_chars));

	if (file_len == 0) {
		in.close();
		out.close();
		return;
	}

	//Строим эту таблицу
	map<unsigned char, long> freq;
	for (int i = 0; i < unique_chars; i++) {
		unsigned char sym = 0;
		long f = 0;
		in.read((char*)&sym, sizeof(sym));
		in.read((char*)&f, sizeof(f));
		freq[sym] = f;
	}

	//Открываем выходной файл
	out.open(outfile, ios::out | ios::binary);
	if (!out.is_open()) {
		cout << "Cannot open output file...\n";
		in.close();
		return;
	}

	//Заполняем таблицу (символ - диапазон)
	map<unsigned char, long>::iterator i;
	map<unsigned char, pair<long, long> > ranges;
	long total = 0;
	for (i = freq.begin(); i != freq.end(); ++i) {
		ranges[i->first] = make_pair(total, total + i->second);
		total += i->second;
	}

	//Вводим константы для определения промежутков целочисленного кодирования
	const unsigned long MAX_VAL = 0xFFFFFFFFUL;
	const unsigned long HALF = 0x80000000UL;
	const unsigned long QUARTER = 0x40000000UL;
	const unsigned long THREE_Q = 0xC0000000UL;

	//Устанавливаем границы целочисленного диапазона и читаем первые 32 бита
	unsigned long low = 0;
	unsigned long high = MAX_VAL;
	unsigned long value = 0;

	read_buffer = 0;
	read_bits_left = 0;

	for (int k = 0; k < 32; k++) {
		value = (value << 1) | (unsigned long)read_bit();
	}

	for (long step = 0; step < file_len; step++) {
		unsigned long long range = (unsigned long long)high - low + 1;
		unsigned long long scaled = (((unsigned long long)value - low + 1) * (unsigned long long)total - 1) / range;

		//Ищем символ с подходящим диапазоном и выписываем его
		unsigned char sym = 0;
		long sym_low = 0;
		long sym_high = 0;
		map<unsigned char, pair<long, long> >::iterator it;
		for (it = ranges.begin(); it != ranges.end(); ++it) {
			if ((long)scaled >= it->second.first && (long)scaled < it->second.second) {
				sym = it->first;
				sym_low = it->second.first;
				sym_high = it->second.second;
				break;
			}
		}
		out.put((char)sym);
		//Сужаем интервал
		high = low + (unsigned long)(range * (unsigned long long)sym_high / (unsigned long long)total) - 1;
		low = low + (unsigned long)(range * (unsigned long long)sym_low / (unsigned long long)total);
		//Нормализуем интервал и сдвигаем value вместе с ним
		while (true) {
			if (high < HALF) {
				//Если интервал в левой части, то ничего не меняем
			}
			//Если интервал в правой части. то вычитаем половину из всех переменных
			else if (low >= HALF) {
				low -= HALF;
				high -= HALF;
				value -= HALF;
			}
			//Если интервал поцентру, отнимаем половину, чтобы сдвинуть влево
			else if (low >= QUARTER && high < THREE_Q) {
				low -= QUARTER;
				high -= QUARTER;
				value -= QUARTER;
			}
			else {
				break;
			}
			low <<= 1; //Расширяем диапазон в 2 раз
			high = (high << 1) | 1; //Аналогично
			value = (value << 1) | (unsigned long)read_bit(); //Также выкидываем
			//старший бит, как и в low и high выше
		}
	}

	in.close();
	out.close();
}

void write_bit(int bit) {
	bit_buffer = (bit_buffer << 1) | (bit & 1);
	bits_in_buffer++;
	if (bits_in_buffer == 8) {
		out.put((char)bit_buffer);
		bit_buffer = 0;
		bits_in_buffer = 0;
	}
}

int read_bit() {
	if (read_bits_left == 0) {
		char ch;
		if (!in.get(ch)) {
			return 0;
		}
		read_buffer = (unsigned char)ch;
		read_bits_left = 8;
	}
	int bit = (read_buffer >> 7) & 1;
	read_buffer <<= 1;
	read_bits_left--;
	return bit;
}

long long get_file_size(char* filename) {
	ifstream f(filename, ios::binary | ios::ate);
	if (!f.is_open()) return -1;
	return (long long)(f.tellg());
}

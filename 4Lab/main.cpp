#include <iostream>
#include <unistd.h>
#include <random>
#include <bitset>
#include <stdio.h>

#define NUM_FRAMES 5

int getRandInterval(int start, int end);
uint16_t getRamAddress(uint16_t address);
uint16_t getData(uint16_t address);
void writeData(uint16_t address, uint16_t data);
void printRam();
void printTable();

// random address format: 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 (bits)
//                        [    unused     ] [table] [  shift  ]

uint16_t table[16];
// table format: 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 (bits)
//               [   unused   ] [      address     ] ^
//                                              present bit

uint16_t ram[NUM_FRAMES * 64];
uint16_t hdd[16 * 64];

int main() {
    uint16_t random_address;
    uint16_t data;

    while (true) {
        random_address = getRandInterval(0, 1024 - 1);
        std::bitset<16> x(random_address);
        printf("\nGenerirana slucjana adresa %d (", random_address);
        for(int i = 15; i >= 0; i--) {
            if(i == 9 || i == 5)
                std::cout << " ";
            if(i >= 10)
                std::cout <<  "\x1B[37m" << x[i] << "\033[0m";
            else
                std::cout << x[i];
        }
        printf(") -> Adresa u tablici %d", (random_address >> 6) & 0b1111);

        data = getData(random_address);
        data++;
        printf("\nZapisujem podatak: %d", data);
        writeData(random_address, data);

        sleep(1);
    }
}

uint16_t getData(uint16_t address) {
    int ramAddress = getRamAddress(address);
    printf("\tAdresa u RAM-u: %d\n", ramAddress);

    int ramData = ram[ramAddress];
    printf("\tZapisani podatci na adresi: %d\n", ramData);

    printTable();
    printRam();

    return ram[ramAddress];
}
void writeData(uint16_t address, uint16_t data) {
    int ramAddress = getRamAddress(address);
    ram[ramAddress] = data;
    printf("\tZapisani podatci na adresi: %d\n", ram[ramAddress]);

    printTable();
    printRam();
}

uint16_t getRamAddress(uint16_t address) {
    // 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0 (>> 6) ->
    //             15 14 13 12 11 10 9 8 7 6 (& 0b1111) ->
    //                               9 8 7 6 (bits)
    int table_address = (address >> 6) & 0b1111;
    int shift = address & 0b111111;
    int ram_address = 0;
    int frame = 0;

    if((table[table_address] & 0b1) == 0) {
        printf("\n\t\x1B[31mPromasaj!!\033[0m\n");
        frame = getRandInterval(0, NUM_FRAMES - 1);
        ram_address = (frame << 6) | shift;
        int prev_address = 0;

        // Checking that none of the frames from translation table contain specified ram frame
        for(int i = 0; i < 16; i++) {
            if(table[i] >> 1 == frame && (table[i] & 0b1) == 1) {
                table[i] = table[i] & (~0b1);
                prev_address = i << 6;
                break;
            }
        }

        // copying the data from ram to disk (whole page size 64)
        for(int i = 0; i < 64; i++) {
            hdd[(prev_address & 0b1111000000) | i] = ram[(frame << 6) | i];
        }
        // copying data from disk to ram (whole page size 64)
        for(int i = 0; i < 64; i++) {
            ram[(frame << 6) | i] = hdd[(address & 0b1111000000) | i];
        }
        // saving the ram location to the table
        table[table_address] = (frame << 1) | 0b1;

        return ram_address;
    }
    else {
        printf("\n\t\x1B[32mPogodak!!\033[0m\n");

        frame = table[table_address] >> 1;
        ram_address = (frame << 6) | shift;

        return ram_address;
    }
}

void printRam() {
    printf("\n\t\t\tRAM");
    for(int i = 0; i < NUM_FRAMES * 64; i++) {
        if(i % 64 == 0)
            printf("\n\t(%d - %d)\tRAM[%d] = ", i, i + 64, (i / 64));
        printf("%d", ram[i]);
    }
    printf("\n");
}

void printTable() {
    printf("\t\t\tTablica\n");
    for(int i = 0; i < 16; i++) {
        std::bitset<16> x(table[i]);

        printf("\t%d\t ", i);

        for(int j = 15; j >= 0; j--) {
            if(j == 10 || j == 0)
                printf(" ");

            if(j > 10)
                std::cout <<  "\x1B[37m" << x[j] << "\033[0m";
            else if(j >= 1)
                std::cout << x[j];
            else {
                if(x[j] == 0)
                    std::cout << "\x1B[31m" << x[j] << "\033[0m";
                else
                    std::cout << "\x1B[32m" << x[j] << "\033[0m";
            }
        }

        printf(" -> %d\n", table[i] >> 1);
    }
}

int getRandInterval(int start, int end) {
    if(end < start)
        return 0;
    // preuzeto s: https://stackoverflow.com/a/7560564
    std::random_device rd; // obtain a random number from hardware
    std::mt19937 gen(rd()); // seed the generator
    std::uniform_int_distribution<> distr(start, end); // define the range

    return distr(gen);
}

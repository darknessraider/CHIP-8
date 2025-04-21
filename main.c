#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define START_ADRESS 0x200
#define FONTSET_SIZE 80
#define FONTSET_START_ADRESS 0x50
#define PROGRAM_LENGTH 4
#define CYAN "\x1b[36m"
#define RESET "\x1b[0m"

struct Chip8 {
	uint8_t registers[16];
	uint8_t memory[4096];
	uint16_t indexRegister;
	uint16_t pc;
	uint16_t stack[16];
	uint8_t sp;
	uint8_t delayTimer;
	uint8_t keypad[16];
	uint32_t video[64 * 32];
	uint16_t opcode;
};

const uint8_t fontset[FONTSET_SIZE] = {
	0xF0, 0x90, 0x90, 0x90, 0xf0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};		

const uint8_t program[PROGRAM_LENGTH] = {
	0x70,0x01,
	0x12,0x00
};

void loadROM(struct Chip8* chip, char const* fileName);
void runInstruction(struct Chip8* chip, uint16_t opcode);
void updateDebugConsole(struct Chip8* chip);
void delay(int seconds);


int main(int argc, char *argv[]) {
	if (argc < 2) {
		perror("Must give a file to load into ROM");
		return 1;
	}


	const char* fileName = argv[1];
	
	struct Chip8* chip = (struct Chip8*) malloc(sizeof(struct Chip8));


	// loadROM(chip, fileName);
	for (int i = 0; i < PROGRAM_LENGTH; i++) {
		printf("%x\n", program[i]);
		chip->memory[START_ADRESS + i] = program[i];
	}

	chip->pc = START_ADRESS;

	for (int i = 0; i < FONTSET_SIZE; ++i) {
		chip->memory[FONTSET_START_ADRESS + i] = fontset[i];
	}



	while (1) {
		uint16_t opcode = chip->memory[chip->pc] << 8 | chip->memory[chip->pc + 1];
		chip->pc += 2;
		runInstruction(chip, opcode);
		updateDebugConsole(chip);


		if (chip->delayTimer) { --chip->delayTimer; }
		sleep(1);
	}

	free(chip);
	return 0;
}

void updateDebugConsole(struct Chip8* chip) {
	system("clear");
	for (int i = 0; i < 16; ++i) {
		uint16_t opcode = (chip->memory[START_ADRESS + i*2] << 8) | chip->memory[START_ADRESS + i*2+1];
		if (i*2 == chip->pc - START_ADRESS) {	
			printf("Register %x: %x | " CYAN "Memory Adress %x: %04x " RESET " \n", i, chip->registers[i], START_ADRESS + i*2, opcode);
		} else {
			printf("Register %x: %x | Memory Adress %x: %04x\n", i, chip->registers[i], START_ADRESS + i*2, opcode);
		}
	}
}

void runInstruction(struct Chip8* chip, uint16_t opcode) {
	uint16_t Vx;
	uint16_t Vy;

	switch ((opcode & 0xf000) >> 12) {	
	case 0x0:
		switch (opcode) {
			case 0x00e0:
				memset(chip->video, 0, sizeof(chip->video));
				break;
			case 0x00ee:
				--chip->sp;
				chip->pc = chip->stack[chip->sp];
		}
		break;

	case 0x1:
		chip->pc = opcode & 0x0fff;
		break;

	case 0x2:
		chip->pc = opcode & 0x0fff;
		chip->sp++;
		chip->stack[chip->sp] = chip->pc;
		break;

	case 0x3:
		if (chip->registers[(opcode & 0x0f00) >> 8] == (opcode & 0x00ff)) {
			chip->pc += 2;
		}
		break;

	case 0x4:
		if (chip->registers[(opcode & 0x0f00) >> 8] != (opcode &0x00ff)) {
			chip->pc += 2;
		}
		break;

	case 0x5:
		if (chip->registers[(opcode & 0x0f00) >> 8] == chip->registers[(opcode & 0x00f0) >> 4]) {
			chip->pc += 2;
		}
		break;

	case 0x6:
		chip->registers[(opcode & 0x0f00) >> 8] = opcode & 0x00ff;
		break;

	case 0x7:
		chip->registers[(opcode & 0x0f00) >> 8] += opcode & 0x0ff;
		break;
	case 0x8:
		Vx = (opcode & 0x0f00) >> 8;
		Vy = (opcode & 0x00f0) >> 4;

		switch (opcode & 0x000f) {
			case 0x0:
				chip->registers[Vx] = chip->registers[Vy];
				break;
			case 0x1:
				chip->registers[Vx] |= chip->registers[Vy];
				break;
			case 0x2:
				chip->registers[Vx] &= chip->registers[Vy];
				break;
			case 0x3:
				chip->registers[Vx] ^= chip->registers[Vy];
				break;
			case 0x4: 
				uint16_t sum = chip->registers[Vx] + chip->registers[Vy];
				if (sum > 0xff) {
					chip->registers[Vx] = sum & 0x0ff;
					chip->registers[0xf] = 0x0f;
					break;
				}
				chip->registers[Vx] = sum;
				break;
			case 0x5:
				if (Vx > Vy) {
					chip->registers[0xf] = 1;
				} else { chip->registers[0xf] = 0; }
				chip->registers[Vx] -= chip->registers[Vy];
				break;
			case 0x6:
				if (chip->registers[Vx] & 0x01 == 1) {
					chip->registers[0xf] = 1;
				} else { chip->registers[0xf] = 0; }
				
				chip->registers[Vx] >>= 1;
				break;	
			case 0x7:
				if (Vy > Vx) {
					chip->registers[0xf] = 1;
				} else { chip->registers[0xf] = 0; }

				chip->registers[Vx] = chip->registers[Vy] - chip->registers[Vx];
				break;
			case 0xe:
				if ((chip->registers[Vx] & 0b10000000) >> 7 == 1) {
					chip->registers[0xf] = 1;
				} else {chip->registers[0xf] = 0;}
				break;	
		}
		break;
	case 0x9:
		Vx = (opcode & 0x0f00) >> 8;
		Vy = (opcode & 0x00f0) >> 4;
		if (chip->registers[Vx] != chip->registers[Vy]){
			chip->pc += 2;
		}
		break;
	case 0xa:
		chip->indexRegister = opcode & 0x0fff;
		break;
	case 0xb:
		chip->pc = (opcode & 0x0fff) + chip->registers[0x0];
		break;
	case 0xc:
		perror("Unimplemented opcode"); // TODO: actually implement this
		break;
	case 0xd:
		perror("Unimplemented opcode");	// TODO: actually implement this
		break;
	case 0xe:
		if ((opcode & 0x00ff) == 0x9e) {
			if (chip->keypad[(opcode & 0x0f00) >> 8]) {
				chip->pc += 2;
			}
		}

		if ((opcode & 0x00ff) == 0xa1) {
			if (!chip->keypad[(opcode & 0x0f00) >> 8]) {
				chip->pc += 2;
			}
		}
		
		break;
	case 0xf:
		Vx = (opcode & 0x0f00) >> 8;
		switch (opcode & 0x00ff) {
			case 0x07:
				chip->registers[Vx] = chip->delayTimer;
				break;
			case 0x0a:
				char done;
				for (int i = 0; i < 0xf; i++) {
					if (chip->keypad[i]) {
						chip->registers[Vx] = i;
						done = 1;
					}
				}

				if (!done) { chip->pc -=2; }

			case 0x15:
				chip->delayTimer = chip->registers[Vx];
				break;
			case 0x1e:
				chip->indexRegister += chip->registers[Vx];
				break;
			case 0x29:
				chip->indexRegister = chip->memory[FONTSET_START_ADRESS + (chip->registers[Vx] * 5)];
				break;
			case 0x33:
				uint8_t value = chip->registers[Vx];

				chip->memory[chip->indexRegister + 2] = value % 10;
				value /= 10;

				chip->memory[chip->indexRegister + 1] = value % 10;
				value /= 10;

				chip->memory[chip->indexRegister] = value % 10;

				break;

			case 0x55:
				for (int i = 0; i <= Vx; i++) {
					chip->memory[chip->indexRegister + i] = chip->registers[i];
				}
				break;
			case 0x65:
				for (int i = 0; i <= Vx; i++) {
					chip->registers[i] = chip->memory[chip->indexRegister + i];
				}	
				break;
		}
	}
}

void loadROM(struct Chip8* chip, char const* fileName) {
	FILE* file = fopen(fileName, "rb");

	if (file == NULL) {
		perror("Failed to open file");
	}

	fseek(file, 0, SEEK_END);
	long fileSize = ftell(file);
	rewind(file);

	uint8_t* buffer = malloc(fileSize);
	if (buffer == NULL) {
		perror("Failed to allocate memory");
		fclose(file);
	}

	size_t bytesRead = fread(buffer, 1, fileSize, file);
	if (bytesRead != fileSize) {
		perror("Failed to read file");
	}

	printf("Loaded %ld bytes from file.\n", fileSize);
	
	for (int i = 0; i < fileSize; i++) {
		chip->memory[START_ADRESS+i] = buffer[i];
	}

	fclose(file);
	free(buffer);
}


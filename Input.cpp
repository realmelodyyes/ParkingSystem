#define _CRT_SECURE_NO_WARNINGS 
#include "Input.h"
#include <iostream>
#include <cstdlib>
#include <cstdio>

void InputManager::generateRandomPlate(char* buffer) {
	const char chars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	strcpy(buffer, "辽A-"); // 车牌为“辽A-” + 随机5位字符

	for (int i = 4; i < 9; i++) {
		buffer[i] = chars[rand() % 36];
	}
	buffer[9] = '\0'; 
}

Car InputManager::generateRandomCar() {
	Car c;
	char plate[20];
	generateRandomPlate(plate);

	int day = 0;
	int hour = rand() % 24;
	int minute = rand() % 60;

	c.setCar(plate, day, hour, minute);
	return c;
}

Car InputManager::manualInputCar() {
	Car c;
	char plate[20];
	int d = 0, h, m;

	inputValidPlate(plate);

	h = safeInputInt(">> 请输入到达时间-小时 (0-23): ", 0, 23);
	m = safeInputInt(">> 请输入到达时间-分钟 (0-59): ", 0, 59);

	c.setCar(plate, d, h, m);
	return c;
}

bool InputManager::readCarFromFile(ifstream& file, Car& outCar) {
	if (!file.is_open()) return false;

	char plate[20];
	int h, m;

	// txt 文件格式为：车牌 时 分
	if (file >> plate >>  h >> m) {
		outCar.setCar(plate, 0, h, m);
		return true;
	}

	return false;
}

int InputManager::safeInputInt(string tip, int min, int max) {
	int num;
	while (true) {
		cout << tip;

		// 尝试读取一个整数
		if (cin >> num) {
			// 检查缓冲区下一个字符是否为 换行符、空格、制表符或结束符
			char nextChar = cin.peek();
			if (nextChar != '\n' && nextChar != ' ' && nextChar != '\t' && nextChar != EOF) {
				cout << " >>> 输入错误，请输入整数（不能包含小数或字母）！" << endl;
				cin.clear(); // 重置输入流状态
				cin.ignore(1000, '\n'); // 清除缓冲区
				continue;
			}
			// 检查范围
			if (num < min || num > max) {
				cout << " >>> 输入错误，范围应在 " << min << "~" << max << " 之间！" << endl;
				cin.ignore(1000, '\n'); // 清除回车符
			}
			// 输入合法
			else {
				cin.ignore(1000, '\n');
				return num;
			}
		}
		// 未读取到数字
		else {
			cin.clear();
			cin.ignore(1000, '\n');
			cout << " >>> 输入错误，请输入整数（不能包含小数或字母）！" << endl;
		}
	}
}

// 输入车牌号
void InputManager::inputValidPlate(char* buffer) {
	char temp[100];

	while (true) {
		cout << ">> 请输入车牌后5位 (数字/字母, 系统自动补全'辽A-'): ";

		if (cin >> temp) {
			cin.ignore(1000, '\n');

			// 长度校验
			if (strlen(temp) != 5) {
				cout << "error：长度错误！请输入由 5 位数字或字母组成的号码。" << endl;
				continue;
			}

			// 内容校验 自动转大写
			bool isAllValid = true;
			for (int i = 0; i < 5; i++) {
				// (unsigned char) 防止中文乱码导致的负数让函数崩溃
				if (islower((unsigned char)temp[i])) {
					temp[i] = toupper((unsigned char)temp[i]);
				}
				// 检查是否为字母或数字
				if (!isalnum((unsigned char)temp[i])) {
					isAllValid = false;
					break;
				}
			}

			if (!isAllValid) {
				cout << "error：含有非法字符！只能输入数字和字母。" << endl;
				continue;
			}

			// 拼接完整车牌
			sprintf(buffer, "辽A-%s", temp);

			cout << " -> 已识别车牌: " << buffer << endl;
			break;
		}
		else {
			cin.clear();
			cin.ignore(1000, '\n');
			cout << "error：输入出错，请重试。" << endl;
		}
	}
}

// 检查文件名是否合法
bool InputManager::checkFilenameFormat(const char* name) {
	size_t len = strlen(name);
	if (len == 0 || len > 40) return false;

	// 检查非法字符
	const char* illegalChars = "\\/:*?\"<>|";
	for (size_t i = 0; i < len; i++) {
		if (strchr(illegalChars, name[i]) != NULL) return false;
	}

	// 以 .txt 结尾
	const char* ext = strrchr(name, '.'); // 从右往左找最后一个点的位置
	if (ext == NULL || strcmp(ext, ".txt") != 0) return false;

	return true;
}

// 输入文件名
void InputManager::inputValidFilename(char* buffer) {
	char tempBuf[100];

	while (true) {
		cout << ">> 请输入文件名 (如 data.txt, 输入 0 取消): ";
		if (cin.peek() == '\n') cin.ignore(); // 防止残留换行符影响 getline
		cin.getline(tempBuf, 100);
		if (cin.fail()) {
			cout << " error：输入内容过长！请重试。" << endl;
			cin.clear();
			cin.ignore(1000, '\n');
			continue;
		}

		// 取消
		if (strcmp(tempBuf, "0") == 0) {
			strcpy(buffer, "0");
			return;
		}

		// 格式校验
		if (!checkFilenameFormat(tempBuf)) {
			cout << "error：文件名非法！(不能含特殊字符，需以.txt结尾)" << endl;
			continue;
		}

		// 存在性校验
		ifstream f(tempBuf);
		if (f.good()) { // 文件成功打开
			f.close();
			strncpy(buffer, tempBuf, 49); // 安全复制
			buffer[49] = '\0';
			break;
		}
		else {
			cout << "error：找不到文件 '" << tempBuf << "'，请检查路径！" << endl;
		}
	}
}
#ifndef INPUT_H
#define INPUT_H

#include "Struct.h"
#include <fstream>
using namespace std;

// 输入管理器类
class InputManager {
public:
	// 随机生成车辆
	static Car generateRandomCar();

	// 人工输入车辆
	static Car manualInputCar();

	// 文件读取车辆
	static bool readCarFromFile(ifstream& file, Car& outCar);

	// 安全输入
	static int safeInputInt(string tip, int min, int max);
	static bool checkFilenameFormat(const char* name);
	static void inputValidPlate(char* buffer);
	static void inputValidFilename(char* buffer);

private:
	// 生成随机车牌
	static void generateRandomPlate(char* buffer);
};

#endif


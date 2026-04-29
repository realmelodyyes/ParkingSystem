#define _CRT_SECURE_NO_WARNINGS 
#include <iostream>
#include <ctime>
#include <fstream>
#include <iomanip>

#include "ParkingSystem.h"
#include "Input.h" 

using namespace std;


int main() {
	srand((unsigned)time(NULL)); // 初始化随机数种子

	// 初始化对象
	GroundLayer ground;
	UndergroundLayer underground;
	WaitingQueue northQueue, southQueue;

	// 打开文件
	ifstream inputFile;
	char filename[50] = "data.txt";

	int choice;

	while (true) {
		cout << "\n================ 立体化停车场管理系统 ================";
		cout << "\n1.人工输入车辆\t  2.随机生成车辆\t  3.文件读取车辆\t";
		cout << "\n4.车辆离开\t  5.查询状态\t  6.自动模拟\t  0.退出\t\n";
		choice = InputManager::safeInputInt(">> 请选择: ", 0, 6);

		// 退出
		if (choice == 0) break;

		switch (choice) {

		case 1: { // 人工输入
			while (true) {
				Car newCar = InputManager::manualInputCar();
				ParkingSystem::parkSingleCar(newCar, ground, underground, northQueue, southQueue);
				int c = InputManager::safeInputInt(">> 是否继续输入? (1:是 / 0:否): ", 0, 1);
				if (c == 0) break;
			}
			break;
		}

		case 2: { // 随机生成
			int count = InputManager::safeInputInt(">> 请输入需要生成的数量: ", 1, 100);

			for (int i = 0; i < count; i++) {
				Car newCar = InputManager::generateRandomCar();
				ParkingSystem::parkSingleCar(newCar, ground, underground, northQueue, southQueue);
			}
			cout << ">> 批量生成完成，共 " << count << " 辆。" << endl;
			break;
		}

		case 3: { // 文件读取
			// 文件已打开
			if (inputFile.is_open()) {
				cout << ">> 当前已打开文件：" << filename << endl;
				if (inputFile.eof()) {
					cout << ">> 【提示】该文件上次已读完。" << endl;
				}
				cout << ">> 1.继续读取该文件  2.关闭并切换新文件" << endl;
				int sub = InputManager::safeInputInt(">> 请选择: ", 1, 2);

				if (sub == 2) {
					inputFile.close();
					cout << ">> 文件已关闭。" << endl;
				}
			}

			// 打开文件
			if (!inputFile.is_open()) {
				InputManager::inputValidFilename(filename);

				if (strcmp(filename, "0") == 0) {
					cout << ">> 操作已取消。" << endl;
					break;
				}

				inputFile.clear(); // 重置状态，防止EOF/Fail
				inputFile.open(filename);
				if (!inputFile.is_open()) {
					cout << ">> error: 无法打开文件，请检查路径。" << endl;
					break;
				}
				cout << ">> 文件打开成功！" << endl;
			}

			int count = InputManager::safeInputInt(">> 请输入读取数量 (-1:读取剩余全部 / 0:取消): ", -1, 100);

			// 取消
			if (count == 0) {
				cout << ">> 操作已取消。" << endl;
				break;
			}

			int successCount = 0;
			Car newCar;
			bool formatError = false;

			// 读全部
			if (count == -1) {
				while (InputManager::readCarFromFile(inputFile, newCar)) {
					ParkingSystem::parkSingleCar(newCar, ground, underground, northQueue, southQueue);
					successCount++;
				}
				if (!inputFile.eof()) {
					// 如果没读到文件尾就停了，说明遇到了格式错误
					formatError = true;
				}
				else {
					cout << ">> 已读完文件所有内容，文件自动关闭。" << endl;
					inputFile.close();
				}
			}
			// 读指定数量
			else if (count > 0) {
				for (int i = 0; i < count; i++) {
					if (InputManager::readCarFromFile(inputFile, newCar)) {
						ParkingSystem::parkSingleCar(newCar, ground, underground, northQueue, southQueue);
						successCount++;
					}
					else {
						if (inputFile.eof()) {
							cout << ">> 文件已读完 (不足 " << count << " 辆)。" << endl;
							inputFile.close();
						}
						else {
							formatError = true;
						}
						break;
					}
				}
			}

			cout << ">> 本次成功读取并处理 " << successCount << " 辆车。" << endl;
			if (formatError) {
				cout << " error：读取中断！请检查文件内容格式。" << endl;
				cout << " 标准格式示例: 辽A-12345 8 30 (车牌 时间 分钟，空格隔开)" << endl;
				inputFile.close();
			}
			break;
		}

		case 4: { // 车辆离开
			char leavePlate[20];
			int d, h, m;
			cout << ">> 【离场登记】";
			InputManager::inputValidPlate(leavePlate);

			Car tempCar;
			bool foundInPark = false;  // 在停车场里找到：需要缴费
			bool foundInQueue = false; // 在队列里找到

			// 在地上
			if (ground.removeCar(leavePlate, tempCar)) {
				foundInPark = true;
			}
			// 在地下
			else if (underground.popCar(leavePlate, tempCar)) {
				foundInPark = true;
			}
			// 在北口排队
			else if (northQueue.leaveQueue(leavePlate)) {
				foundInQueue = true;
				cout << ">> 车辆从【北口】队列中离开，未产生费用。" << endl;
			}
			// 在南口排队
			else if (southQueue.leaveQueue(leavePlate)) {
				foundInQueue = true;
				cout << ">> 车辆从【南口】队列中离开，未产生费用。" << endl;
			}

			if (foundInPark) {
				d = InputManager::safeInputInt(">> 输入停车天数 (0-365): ", 0, 365);
				h = InputManager::safeInputInt(">> 输入离开小时 (0-23): ", 0, 23);
				m = InputManager::safeInputInt(">> 输入离开分钟 (0-59): ", 0, 59);
				Time exitTime(d, h, m);
				// 算钱
				ParkingSystem::processPayment(tempCar, exitTime);
				// 补位
				ParkingSystem::tryMoveFromQueue(ground, underground, northQueue, southQueue);
			}
			else if (!foundInQueue) {
				cout << ">> 未找到该车辆。" << endl;
			}
			break;
		}

		case 5: { // 查询状态
			cout << "\n------- 当前状态 -------" << endl;
			cout << "地上停车场: " << ground.getCount() << " / " << MAX_GROUND << endl;
			cout << "地下停车场: " << underground.getCount() << " / " << MAX_UNDERGROUND << endl;
			cout << "北口等待数: " << northQueue.getLength() << endl;
			cout << "南口等待数: " << southQueue.getLength() << endl;
			cout << "------------------------" << endl;
			break;
		}

		case 6:  // 自动模拟
			ParkingSystem::runDemoMode(ground, underground, northQueue, southQueue);
			break;
		}
	}
	return 0;
}
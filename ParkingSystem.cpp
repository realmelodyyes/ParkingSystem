#define _CRT_SECURE_NO_WARNINGS 
#include "ParkingSystem.h"
#include "Input.h"
#include <iostream>
#include <iomanip>
#include <windows.h>

using namespace std;

void ParkingSystem::processPayment(Car& car, Time exitTime) {
	car.leaveTime = exitTime;

	// 计算停车费
	int duration = car.arriveTime.getDurationHours(exitTime);
	car.cost = duration * PRICE_PER_HOUR;

	cout << "\n========== 缴费通知单 ==========" << endl;
	cout << "车牌号码: " << car.plate << endl;
	cout << "停放位置: ";
	if (car.spotNumber == STATE_UNDERGROUND) cout << "地下停车场";
	else cout << "地上停车场 " << car.spotNumber + 1 << " 号位";
	cout << endl;

	cout << "入场时间: 第" << car.arriveTime.day << "天 "
		<< setfill('0') << setw(2) << car.arriveTime.hour << ":"
		<< setfill('0') << setw(2) << car.arriveTime.minute << endl;

	cout << "出场时间: 第" << exitTime.day << "天 "
		<< setfill('0') << setw(2) << exitTime.hour << ":"
		<< setfill('0') << setw(2) << exitTime.minute << endl;

	cout << "停车时长: " << duration << " 小时" << endl;
	cout << "应付金额: " << car.cost << " 元" << endl;
	cout << "================================" << endl;
}

void ParkingSystem::tryMoveFromQueue(GroundLayer& ground, UndergroundLayer& underground,
	WaitingQueue& northQ, WaitingQueue& southQ) {
	if (northQ.isEmpty() && southQ.isEmpty()) return;  // 没人排队

	// 用静态变量记录应该进场的口，实现南北口车辆交替进场
	static bool isNorthTurn = true;

	WaitingQueue* targetQ = nullptr;
	const char* qName = "";

	if (!northQ.isEmpty() && !southQ.isEmpty()) {
		// 两边都有车时交替
		if (isNorthTurn) {
			targetQ = &northQ; qName = "北口";
			isNorthTurn = false; // 下次南口
		}
		else {
			targetQ = &southQ; qName = "南口";
			isNorthTurn = true;  // 下次北口
		}
	}
	else if (!northQ.isEmpty()) {
		// 只有北口有人
		targetQ = &northQ; qName = "北口";
	}
	else {
		// 只有南口有人
		targetQ = &southQ; qName = "南口";
	}

	Car qCar;

	// 先停地上再停地下
	if (!ground.isFull()) {
		targetQ->dequeue(qCar);
		bool fromNorth = (targetQ == &northQ);
		int index = ground.addCar(qCar, fromNorth);
		cout << ">> " << qName << "排队车辆 " << qCar.plate
			<< " 停入【地上停车场】" << index + 1 << "号位。" << endl;
	}
	else if (!underground.isFull()) {
		targetQ->dequeue(qCar);
		underground.pushCar(qCar);
		cout << ">> " << qName << "排队车辆 " << qCar.plate
			<< " 停入【地下停车场】。" << endl;
	}
}

void ParkingSystem::parkSingleCar(Car& newCar, GroundLayer& ground, UndergroundLayer& underground,
	WaitingQueue& northQueue, WaitingQueue& southQueue) {

	// 检查是否重复入场
	if (ground.hasCar(newCar.plate) || underground.hasCar(newCar.plate) ||
		northQueue.hasCar(newCar.plate) || southQueue.hasCar(newCar.plate)) {
		cout << "   -> error: " << newCar.plate << " 已存在于场内或队列中，拒绝重复进入！" << endl;
		return;
	}

	// 1. 尝试停地上
	if (!ground.isFull()) {
		// 随机选择北口或南口进场
		bool fromNorth = (rand() % 2 == 0);
		int index = ground.addCar(newCar, fromNorth);

		cout << "   -> " << newCar.plate << " 成功停入地上停车场 "
			<< index + 1 << " 号位。 " << endl;
	}
	// 2. 尝试停地下
	else if (!underground.isFull()) {
		underground.pushCar(newCar);
		cout << "   -> " << newCar.plate << " 成功停入地下停车场。" << endl;
	}
	// 3. 都没有空位，开始排队
	else {
		if (northQueue.getLength() <= southQueue.getLength()) {
			newCar.spotNumber = STATE_WAITING_NORTH;
			northQueue.enqueue(newCar);
			cout << "   -> [排队] " << newCar.plate << " 进入【北口】队列。" << endl;
		}
		else {
			newCar.spotNumber = STATE_WAITING_SOUTH;
			southQueue.enqueue(newCar);
			cout << "   -> [排队] " << newCar.plate << " 进入【南口】队列。" << endl;
		}
	}
}

void ParkingSystem::getRandomParkedPlate(const GroundLayer& ground, const UndergroundLayer& underground, char* outPlate) {
	outPlate[0] = '\0';

	int gCount = ground.getCount();       // 地上车数量
	int uCount = underground.getCount();  // 地下车数量
	int total = gCount + uCount;          // 总车数量

	if (total == 0) return; // 没车

	// 全场随机抽签
	int index = rand() % total;

	// 抽到地上车辆
	if (index < gCount) {
		int currentFound = 0; // 记录当前访问过的地上车辆数

		for (int i = 0; i < MAX_GROUND; i++) {
			if (ground.getStatus(i)) {
				if (currentFound == index) { // 找到目标车
					strcpy(outPlate, ground.getCar(i).plate);
					return;
				}
				currentFound++;
			}
		}
	}
	// 抽到地下车辆
	else {
		int uIndex = index - gCount;

		// 栈底是0，栈顶是 count-1
		Car c = underground.getCar(uIndex);
		if (c.plate[0] != '\0') {
			strcpy(outPlate, c.plate);
		}
	}
}



void ParkingSystem::runDemoMode(GroundLayer& ground, UndergroundLayer& underground,
	WaitingQueue& northQ, WaitingQueue& southQ) {

	cout << "\n============================ 自动演示模式 ============================" << endl;
	cout << ">> 正在初始化车辆..." << endl;

	// 1. 尝试读取文件
	ifstream file("data.txt");
	Car tempCar;
	if (file.is_open()) {
		while (InputManager::readCarFromFile(file, tempCar)) {
			if (ground.isFull() && underground.isFull() && northQ.getLength() > 5) break;
			parkSingleCar(tempCar, ground, underground, northQ, southQ);
		}
		file.close();
	}

	// 2. 继续生成随机车辆，直到两个队列都有人
	cout << ">> 正在补充随机车辆以填满停车场并使南北两队都至少有两辆车..." << endl;
	while (northQ.getLength() < 2 || southQ.getLength() < 2) {
		tempCar = InputManager::generateRandomCar();
		parkSingleCar(tempCar, ground, underground, northQ, southQ);
		Sleep(50);
	}

	cout << "\n【状态】停车场已满，且已有车辆排队。" << endl;
	Sleep(1000);

	// 演示车辆离开与补位
	cout << "\n>> 演示车辆离开与自动补位（执行3轮）..." << endl;

	char plateToLeave[20];

	for (int i = 1; i <= 3; i++) {
		Sleep(1000);
		cout << "\n--------- 【 第 " << i << " 轮演示 】 ---------" << endl;
		getRandomParkedPlate(ground, underground, plateToLeave);
		if (plateToLeave[0] != '\0') {
			cout << ">> 请求车辆离开: " << plateToLeave << endl;
			Sleep(1000);

			Car outCar;
			bool found = false;

			// 尝试从地上移除
			if (ground.removeCar(plateToLeave, outCar)) {
				found = true;
				cout << "   -> 车辆在【地上停车场】找到，正在驶离..." << endl;
			}
			// 尝试从地下移除
			else if (underground.popCar(plateToLeave, outCar)) {
				found = true;
				cout << "   -> 车辆在【地下停车场】找到，正在出栈..." << endl;
			}

			if (found) {
				int randDay = rand() % 7;
				int randHour = rand() % 24;
				int randMinute = rand() % 60;

				Time exitTime(randDay, randHour, randMinute);

				// 若时间比停入的时间早：强制加一天
				if (!randDay) {
					if (exitTime.hour < outCar.arriveTime.hour ||
						(exitTime.hour == outCar.arriveTime.hour && exitTime.minute <= outCar.arriveTime.minute)) {
						exitTime.day++;
					}
				}

				// 计费
				processPayment(outCar, exitTime);
				Sleep(1000);

				// 自动补位
				cout << ">> 正在执行排队车辆补位..." << endl;
				tryMoveFromQueue(ground, underground, northQ, southQ);
			}
			else {
				cout << ">> error: 随机生成的车牌未找到。" << endl;
			}
		}
		else {
			cout << ">> error: 停车场是空的，无法演示离开。" << endl;
			break;
		}
	}

	cout << "\n============================ 自动演示结束 ============================" << endl;
}
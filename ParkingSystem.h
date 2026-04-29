#ifndef PARKING_SYSTEM_H
#define PARKING_SYSTEM_H

#include "Struct.h"
#include "Ground.h"
#include "Underground.h"
#include "Queue.h"

class ParkingSystem {
public:
	// 计算停车费
	static void processPayment(Car& car, Time exitTime);

	// 排队补位
	static void tryMoveFromQueue(GroundLayer& ground, UndergroundLayer& underground,
		WaitingQueue& northQ, WaitingQueue& southQ);

	// 处理新来车辆
	static void parkSingleCar(Car& newCar, GroundLayer& ground, UndergroundLayer& underground,
		WaitingQueue& northQueue, WaitingQueue& southQueue);
	
	// 获取随机车牌
	static void getRandomParkedPlate(const GroundLayer& ground, const UndergroundLayer& underground, char* outPlate);
	
	// 自动模拟
	static void runDemoMode(GroundLayer& ground, UndergroundLayer& underground,
		WaitingQueue& northQ, WaitingQueue& southQ);
};

#endif
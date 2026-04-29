#define _CRT_SECURE_NO_WARNINGS 
#include <iostream>
#include <ctime>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include <windows.h>
#include <graphics.h> // MOUSEMSG

#include "ParkingSystem.h"
#include "Input.h" 

using namespace std;

int main() {
    // 基础初始化
    system("chcp 65001");
    srand((unsigned)time(NULL));

    // 核心数据
    GroundLayer ground;
    UndergroundLayer underground;
    WaitingQueue northQueue, southQueue;

    // 启动图形界面
    ParkingSystem::initGUI();

    // 消息循环
    while (true) {
        // 1. 渲染界面
        ParkingSystem::refreshGUI(ground, underground, northQueue, southQueue);

        // 2. 处理鼠标输入
        if (MouseHit()) {
            MOUSEMSG msg = GetMouseMsg();
            if (msg.uMsg == WM_LBUTTONDOWN) {

                // 检查点中了哪个按钮
                int choice = ParkingSystem::checkButtonClick(msg.x, msg.y);

                if (choice == -1) continue; // 没点中

                switch (choice) {
                    // [1. 人工进车]
                case 1: {
                    char plate[20];
                    if (ParkingSystem::showInputPlate(plate)) {
                        // 默认8:00入场
                        Car newCar;
                        newCar.setCar(plate, 0, 8, 0);

                        // 默认自动分配(0)
                        ParkingSystem::parkSingleCar(newCar, ground, underground, northQueue, southQueue, 0);
                    }
                    break;
                }

                      // [2. 随机进车]
                case 2: {
                    int n = ParkingSystem::showInputCount("随机生成数量");
                    if (n > 0) {
                        for (int i = 0; i < n; i++) {
                            Car c = InputManager::generateRandomCar();
                            ParkingSystem::parkSingleCar(c, ground, underground, northQueue, southQueue);
                        }
                    }
                    break;
                }

                      // [3. 文件读取]
                case 3: {
                    ifstream file("data.txt");
                    if (file.is_open()) {
                        int count = ParkingSystem::showInputCount("读取数量(-1全部)");

                        // 读全部
                        if (count == -1) {
                            Car c;
                            while (InputManager::readCarFromFile(file, c)) {
                                if (ground.isFull() && underground.isFull() && northQueue.getLength() > 5) break;
                                ParkingSystem::parkSingleCar(c, ground, underground, northQueue, southQueue);
                            }
                        }
                        // 读 N 个
                        else if (count > 0) {
                            Car c;
                            for (int i = 0; i < count; i++) {
                                if (InputManager::readCarFromFile(file, c))
                                    ParkingSystem::parkSingleCar(c, ground, underground, northQueue, southQueue);
                            }
                        }
                        file.close();
                    }
                    break;
                }

                      // [4. 车辆离开]
                case 4: {
                    char plate[20];
                    if (ParkingSystem::showInputPlate(plate)) {
                        Car temp;
                        bool found = false;

                        // 查找
                        if (ground.removeCar(plate, temp)) found = true;
                        else if (underground.popCar(plate, temp)) found = true;

                        // 队列离开不计费
                        else if (northQueue.leaveQueue(plate) || southQueue.leaveQueue(plate)) {
                            // 默默离开，或者弹个窗提示 "已离队"
                        }

                        if (found) {
                            // 模拟时间流逝
                            Time exitTime = temp.arriveTime;
                            exitTime.hour += 2;

                            // 弹窗缴费 (阻塞直到确认)
                            ParkingSystem::processPayment(temp, exitTime); // 算钱
                            ParkingSystem::showPayment(temp);              // 弹窗

                            // 补位
                            ParkingSystem::tryMoveFromQueue(ground, underground, northQueue, southQueue);
                        }
                    }
                    break;
                }

                      // [5. 刷新/查询] (空操作，因为 loop 就在刷新)
                case 5: {
                    // 可以在这里重置某些状态，目前什么都不用做
                    break;
                }

                      // [6. 自动模拟]
                case 6: {
                    // 这个函数内部有循环和刷新逻辑，会阻塞主循环直到演示结束
                    ParkingSystem::runDemoMode(ground, underground, northQueue, southQueue);
                    break;
                }

                      // [0. 退出]
                case 0: // checkButtonClick返回0对应第7个按钮(退出)
                    ParkingSystem::closeGUI();
                    return 0;
                }
            }
        }

        Sleep(10); // 降低 CPU 占用
    }
    return 0;
}
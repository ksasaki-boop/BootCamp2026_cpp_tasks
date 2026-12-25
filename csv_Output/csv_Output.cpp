#include <stdio.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <queue>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <conio.h>  // _kbhit()を使うため．Windows向け

/*----------------------------------------------------------------------*/
//Todo 課題3 "crlserial2026.hpp"というヘッダファイルをインクルードして使ってください．
#include "crlserial2026.hpp"
/*----------------------------------------------------------------------*/

#define PORT TEXT("COM8") // ポートを設定（デバイスマネージャーで確認．COM10以上は TEXT("\\\\.\\COM10") と書く）
#define BAUD 115200 // ボーレートを設定
#define DATA_NUM 3 // データを読み込む個数（カンマ区切りの列数）を設定．X軸, Y軸, SW の3個

// 受信スレッドとmainスレッドで共有するもの
std::queue<std::vector<std::string>> g_queue; // 受信した1行分のデータを並べるキュー
std::mutex g_mutex;                           // g_queueを同時に触らないための鍵
std::atomic<bool> g_running(true);            // falseになったら両方のスレッドを終了する

// 受信スレッド：シリアル通信を1行ずつ受信して，キューに入れる
void receiveThread(crlSerial *serial) {
    bool first_line = true;
    while (g_running) {
        std::vector<std::string> row(DATA_NUM);
        int n = serial->read_sci(DATA_NUM, row.data()); // 1行届くまでここで待つ

        if (n == 0) { // 読み込み失敗（USBケーブルが抜けたときなど）
            std::cerr << "#error: serial read failed" << std::endl;
            g_running = false;
            break;
        }
        if (first_line) { // 最初の行は途中から受信している可能性があるので捨てる
            first_line = false;
            continue;
        }
        if (n != DATA_NUM) continue; // 個数が足りない行（"\r\n"による空行など）は捨てる

        std::lock_guard<std::mutex> lock(g_mutex);
        g_queue.push(row);
    }
}

// キューに溜まっているデータを全部取り出してcsvに保存する．保存した行数を返す
int saveQueue(std::ofstream &ofs) {
    // ロックする時間を短くするため，中身だけ素早く受け取り，書き込みはロックの外で行う
    std::queue<std::vector<std::string>> received;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        std::swap(received, g_queue);
    }

    int count = 0;
    while (!received.empty()) {
        const std::vector<std::string> &row = received.front();
        std::string line = row[0];
        for (int i = 1; i < DATA_NUM; i++) {
            line += "," + row[i];
        }
        ofs << line << std::endl; // endlで毎行ファイルに確定させる（強制終了してもデータが残る）
        std::cout << line << std::endl;
        count++;
        received.pop();
    }
    return count;
}

int main() {
    /*----------------------------------------------------------------------*/
    //Todo 課題3 コントローラーの入力をシリアルポートから受け取り，それをcsvに書き込んでください．
    crlSerial serial(PORT, BAUD);
    if (!serial.check()) return 1; // ポートを開けなかったとき

    std::ofstream ofs("joystick.csv");
    if (!ofs) {
        std::cerr << "#error: cannot open joystick.csv" << std::endl; // Excelで開いたままのときなど
        return 1;
    }
    ofs << "x,y,sw" << std::endl;

    std::thread receiver(receiveThread, &serial);
    std::cout << "Recording... press any key to stop" << std::endl;

    int count = 0;
    while (g_running) {
        count += saveQueue(ofs);         // データがあればcsvに保存
        if (_kbhit()) g_running = false; // 何かキーが押されたら終了
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    // 受信スレッドは次の1行が届くまで終われない．マイコンが止まっているとjoinで待ち続けるので，
    // 先に受信済みのデータを保存しておく
    count += saveQueue(ofs);
    std::cout << "Stopping..." << std::endl;
    receiver.join();
    count += saveQueue(ofs); // 終了を待つ間に届いた最後の1行も保存する

    std::cout << "Saved " << count << " rows to joystick.csv" << std::endl;
    return 0;
    /*----------------------------------------------------------------------*/
}

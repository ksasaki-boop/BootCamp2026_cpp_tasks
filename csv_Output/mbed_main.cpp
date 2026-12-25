// 課題2.3 マイコン側（Mbed Studioのmain.cppに貼り付けて使う．CLionではビルドしない）
// ジョイスティックの値を "X,Y,SW" のカンマ区切りでPCへ送信する
#include "mbed.h"

// ピンは自分の配線に合わせて変更する
AnalogIn x_axis(A0);
AnalogIn y_axis(A1);
DigitalIn sw(D2, PullUp); // PullUpなので，押すと0，離すと1
DigitalOut led(D3);

// printfの送信先をUSBシリアルにして，ボーレートをPC側のBAUDと合わせる
BufferedSerial pc(USBTX, USBRX, 115200);
FileHandle *mbed::mbed_override_console(int fd) {
    return &pc;
}

int main() {
    while (true) {
        int x = (int)(x_axis.read() * 1000); // 0~1000に変換
        int y = (int)(y_axis.read() * 1000);
        int pressed = 0;
        if (sw.read() == 0) {
            pressed = 1;
        }
        led = pressed;

        // 数値とカンマだけを送る（"X_Value: "などの文字を付けると，そのままcsvに入ってしまう）
        printf("%d,%d,%d\n", x, y, pressed);
        ThisThread::sleep_for(20ms);
    }
}

#include <SoftwareSerial.h>

// 블루투스 설정: A1(디지털 15번)을 수신 RX, A2(디지털 16번)를 송신 TX로 지정
SoftwareSerial BTSerial(15, 16); 

// 모터 드라이버 핀 번호
#define EA 3
#define EB 11
#define M_IN1 4
#define M_IN2 5
#define M_IN3 13
#define M_IN4 12

// 초음파 센서 핀 설정
#define echo 6           
#define trig 7           

// 검증된 모터 정방향 벡터 및 천천히 속도(150) 설정
int motorA_vector = 0;  
int motorB_vector = 0;  
int motor_speed = 150; 

// 자율 제어 목표 거리 변수 (0이면 수동 대기 상태)
int target_distance = 0; 

int read_ultasonic(void);
void motor_con(int M1, int M2); 

void setup() 
{
    // 모터 및 초음파 핀 출력 설정
    pinMode(EA, OUTPUT);    pinMode(EB, OUTPUT);
    pinMode(M_IN1, OUTPUT); pinMode(M_IN2, OUTPUT);
    pinMode(M_IN3, OUTPUT); pinMode(M_IN4, OUTPUT);
    pinMode(trig, OUTPUT);  pinMode(echo, INPUT);
    
    motor_con(0, 0); // 처음엔 안전하게 정지 상태로 시작

    BTSerial.begin(9600); // 블루투스 구동
}

void loop() 
{
    // 1. 스마트폰 앱에서 블루투스 신호가 들어왔는지 확인
    if (BTSerial.available()) 
    {
        char cmd = BTSerial.read(); 
        
        switch (cmd) 
        {
            case '1': // 25cm 유지 명령
                target_distance = 25;
                break;
            case '2': // 50cm 유지 명령
                target_distance = 50;
                break;
            case '3': // 75cm 유지 명령
                target_distance = 75;
                break;
            case '4': // 100cm(1m) 유지 명령
                target_distance = 100;
                break;
            case 'S': // 비상 정지 및 자율 모드 탈출
                target_distance = 0;
                motor_con(0, 0);
                break;
        }
    }

    // 2. 목표 거리가 지정되었을 때만 초음파 센서 기반 실시간 주행 가동
    if (target_distance > 0) 
    {
        int current_distance = read_ultasonic(); // 현재 벽과의 거리 측정
        
        // 1미터 이내의 정밀한 주행 구역이므로 
        // 오차 허용 범위를 기존보다 좁혀 정밀하게 ±3cm로 타이트하게 튜닝했습니다.
        int margin = 3; 

        // 센서가 정상 측정 범위(2cm~150cm 이하) 내에 있을 때만 안전 구동
        if (current_distance > 2 && current_distance < 150) 
        {
            if (current_distance < (target_distance - margin)) {
                motor_con(-motor_speed, -motor_speed); // 지정 거리보다 가까우면 후진하여 물러남
            }
            else if (current_distance > (target_distance + margin)) {
                motor_con(motor_speed, motor_speed);   // 지정 거리보다 멀면 전진하여 다가옴
            }
            else {
                motor_con(0, 0);                       // 목표 오차범위 내 안착 시 정지 대기
            }
        }
        else {
            // 벽 인식을 놓치거나 이상 현상이 발생하면 안전을 위해 제자리 정지
            motor_con(0, 0); 
        }
    }
    
    delay(40); // 시스템 안정화를 위한 딜레이
}

// 초음파 거리 측정 함수
int read_ultasonic(void) 
{
    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    
    // 1.5미터 수준을 안정적으로 잡아내는 안전 타임아웃 30,000ms 세팅
    long duration = pulseIn(echo, HIGH, 30000); 
    if (duration == 0) return 0; 
    
    return (duration * 0.034 / 2); // 마이크로초 시간을 cm 거리로 환산
}

// 검증된 디지털 전력 모터 구동 함수
void motor_con(int M1, int M2)     
{
    if (M1 > 0) {
        analogWrite(EA, M1);
        digitalWrite(M_IN1, motorA_vector);
        digitalWrite(M_IN2, !motorA_vector);
    }
    else if (M1 < 0) {
        analogWrite(EA, abs(M1));
        digitalWrite(M_IN1, !motorA_vector);
        digitalWrite(M_IN2, motorA_vector);
    }
    else {
        digitalWrite(EA, LOW);
        digitalWrite(M_IN1, LOW);
        digitalWrite(M_IN2, LOW);
    }

    if (M2 > 0) {
        analogWrite(EB, M2);
        digitalWrite(M_IN3, motorB_vector);
        digitalWrite(M_IN4, !motorB_vector);
    }
    else if (M2 < 0) {
        analogWrite(EB, abs(M2));
        digitalWrite(M_IN3, !motorB_vector);
        digitalWrite(M_IN4, motorB_vector);
    }
    else {
        digitalWrite(EB, LOW);
        digitalWrite(M_IN3, LOW);
        digitalWrite(M_IN4, LOW);
    }
}

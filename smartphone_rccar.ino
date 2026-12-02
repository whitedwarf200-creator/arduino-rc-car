#include <SoftwareSerial.h>

// 블루투스 설정: A1(RX), A2(TX) 정석 배선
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

// 라인 트레이서 센서 핀 설정 (정상 작동한다고 가정)
#define R_Sensor 8       
#define C_Sensor 9       
#define L_Sensor 10      

// 이용자님 맞춤형 방향 벡터(0) 및 기본 속도(150) 설정
int motorA_vector = 0;  
int motorB_vector = 0;  
int motor_speed = 150; 

// 자율 제어 목표 거리 변수 (0이면 수동 대기 상태)
int target_distance = 0; 

int read_ultasonic(void);
void motorA_con(int M1);
void motorB_con(int M2);

void setup() 
{
    // 모터, 초음파, 라인센서 핀 설정
    pinMode(EA, OUTPUT);    pinMode(EB, OUTPUT);
    pinMode(M_IN1, OUTPUT); pinMode(M_IN2, OUTPUT);
    pinMode(M_IN3, OUTPUT); pinMode(M_IN4, OUTPUT);
    pinMode(trig, OUTPUT);  pinMode(echo, INPUT);
    pinMode(R_Sensor, INPUT); pinMode(C_Sensor, INPUT); pinMode(L_Sensor, INPUT);
    
    motorA_con(0); motorB_con(0); // 초기 정지
    BTSerial.begin(9600); // 블루투스 구동
}

void loop() 
{
    // 1. 스마트폰 앱에서 블루투스 신호가 들어왔는지 확인 (25, 50, 75, 100cm)
    if (BTSerial.available()) 
    {
        char cmd = BTSerial.read(); 
        
        switch (cmd) 
        {
            case '1': target_distance = 25;  break;
            case '2': target_distance = 50;  break;
            case '3': target_distance = 75;  break;
            case '4': target_distance = 100; break;
            case 'S': // 비상 정지 명령
                target_distance = 0;
                motorA_con(0); motorB_con(0);
                break;
        }
    }

    // 2. 목표 거리가 지정되었을 때만 융합 주행 제어 가동
    if (target_distance > 0) 
    {
        int current_distance = read_ultasonic(); // 현재 벽과의 거리 측정
        int margin = 3;                          // 오차 허용 범위 (±3cm)

        // 초음파 센서가 정상 측정 범위 내에 있을 때만
        if (current_distance > 2 && current_distance < 150) 
        {
            // [A 구역: 지정 거리보다 가까우므로 '후진'해야 하는 상황]
            if (current_distance < (target_distance - margin)) 
            {
                // 후진 중에도 라인 트레이서 센서 값에 따라 궤도를 보정하여 옆으로 새지 않게 함
                if (digitalRead(L_Sensor)) {
                    motorA_con(-motor_speed); motorB_con(0); // 왼쪽으로 치우치면 우측 바퀴 제어
                }
                else if (digitalRead(R_Sensor)) {
                    motorA_con(0); motorB_con(-motor_speed); // 오른쪽으로 치우치면 좌측 바퀴 제어
                }
                else {
                    motorA_con(-motor_speed); motorB_con(-motor_speed); // 똑바르면 동시 후진
                }
            }
            // [B 구역: 지정 거리보다 멀므로 '전진'해야 하는 상황]
            else if (current_distance > (target_distance + margin)) 
            {
                // 책의 원본 라인트레이싱 알고리즘을 적용하여 똑바로 전진
                if (digitalRead(L_Sensor)) {
                    motorA_con(motor_speed); motorB_con(-(motor_speed)); // 왼쪽 탈선 시 우회전 보정
                }
                else if (digitalRead(R_Sensor)) {
                    motorA_con(-(motor_speed)); motorB_con(motor_speed); // 오른쪽 탈선 시 좌회전 보정
                }
                else {
                    motorA_con(100); motorB_con(100); // 가운데 정렬 시 똑바로 전진
                }
            }
            // [C 구역: 목표 거리에 정확히 안착한 상황]
            else 
            {
                motorA_con(0); motorB_con(0); // 대기 정지
            }
        }
        else {
            motorA_con(0); motorB_con(0); // 센서 값 범위 이탈 시 안전 정지
        }
    }
    
    delay(40); 
}

// 검증된 초음파 거리 측정 함수
int read_ultasonic(void) 
{
    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    
    long duration = pulseIn(echo, HIGH, 30000); 
    if (duration == 0) return 0; 
    
    return (duration * 0.034 / 2);
}

// 모터 A 제어 함수
void motorA_con(int M1) 
{
    if (M1 > 0) {
        digitalWrite(M_IN1, motorA_vector);
        digitalWrite(M_IN2, !motorA_vector);
    }
    else if (M1 < 0) {
        digitalWrite(M_IN1, !motorA_vector);
        digitalWrite(M_IN2, motorA_vector);
    }
    else {
        digitalWrite(M_IN1, LOW);
        digitalWrite(M_IN2, LOW);
    }
    analogWrite(EA, abs(M1));
}

// 모터 B 제어 함수
void motorB_con(int M2) 
{
    if (M2 > 0) {
        digitalWrite(M_IN3, motorB_vector);
        digitalWrite(M_IN4, !motorB_vector);
    }
    else if (M2 < 0) {
        digitalWrite(M_IN3, !motorB_vector);
        digitalWrite(M_IN4, motorB_vector);
    }
    else {
        digitalWrite(M_IN3, LOW);
        digitalWrite(M_IN4, LOW);
    }
    analogWrite(EB, abs(M2));
}

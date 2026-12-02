#include <SoftwareSerial.h>
#include <Wire.h> // I2C 디지털 센서 통신 라이브러리

// 블루투스 설정: A1(RX), A2(TX) 정석 배선 그대로 유지
SoftwareSerial BTSerial(15, 16); 

// 모터 드라이버 핀 번호
#define EA 3
#define EB 11
#define M_IN1 4
#define M_IN2 5
#define M_IN3 13
#define M_IN4 12

// 초음파 및 조도 센서 핀 설정
#define echo 6           
#define trig 7           
const int SENSOR_I2C_ADDR = 0x23; // 스캔으로 찾아낸 B-LUX 센서 주소

// 라인 트레이서 센서 핀 설정 (정상 작동한다고 가정)
#define R_Sensor 8       
#define C_Sensor 9       
#define L_Sensor 10      

// 검증된 모터 정방향 벡터 및 기본 속도(150) 설정
int motorA_vector = 0;  
int motorB_vector = 0;  
int motor_speed = 150; 

int target_distance = 0;          // 자율 제어 목표 거리 (0이면 대기 상태)
unsigned long last_send_time = 0; // 스마트폰으로 조도 데이터 전송할 타이밍 변수

int read_ultasonic(void);
int read_smart_lux(void); 
void motorA_con(int M1);
void motorB_con(int M2);

void setup() 
{
    // 모든 핀들의 출력/입력 모드 설정
    pinMode(EA, OUTPUT);    pinMode(EB, OUTPUT);
    pinMode(M_IN1, OUTPUT); pinMode(M_IN2, OUTPUT);
    pinMode(M_IN3, OUTPUT); pinMode(M_IN4, OUTPUT);
    pinMode(trig, OUTPUT);  pinMode(echo, INPUT);
    pinMode(R_Sensor, INPUT); pinMode(C_Sensor, INPUT); pinMode(L_Sensor, INPUT);
    
    motorA_con(0); motorB_con(0); // 초기 정지 상태로 대기

    BTSerial.begin(9600); // 블루투스 구동
    Wire.begin();         // I2C 통신 시작
}

void loop() 
{
    // 1. 스마트폰 앱에서는 오직 거리 지정 및 비상 정지 신호만 받습니다.
    if (BTSerial.available()) 
    {
        char cmd = BTSerial.read(); 
        
        switch (cmd) 
        {
            case '1': target_distance = 25;  break; // 25cm 유지 주행 시작
            case '2': target_distance = 50;  break; // 50cm 유지 주행 시작
            case '3': target_distance = 75;  break; // 75cm 유지 주행 시작
            case '4': target_distance = 100; break; // 100cm 유지 주행 시작
            case 'S': // 비상 정지 및 자율 모드 해제
                target_distance = 0;
                motorA_con(0); motorB_con(0);
                break;
        }
    }

    // 2. 0.5초마다 B-LUX 센서가 측정한 정밀 밝기(Lux) 값을 스마트폰 터미널로 전송
    if (millis() - last_send_time >= 500) 
    {
        int lux_val = read_smart_lux(); 
        BTSerial.print("Smart Lux: ");
        BTSerial.println(lux_val); 
        last_send_time = millis();
    }

    // 3. 목표 거리가 지정되었을 때만 [초음파 거리유지 + 라인트레이싱 조향수정] 결합 로직 작동
    if (target_distance > 0) 
    {
        int current_distance = read_ultasonic(); // 현재 벽과의 거리 측정
        int margin = 3;                          // 오차 허용 범위 (±3cm)

        if (current_distance > 2 && current_distance < 150) 
        {
            // ---- [A 구역: 지정 거리보다 가까우므로 '후진'해야 하는 상황] ----
            if (current_distance < (target_distance - margin)) 
            {
                // 후진 중에도 검은 선을 벗어나지 않게 라인 센서 값에 따라 좌우 균형 보정
                if (digitalRead(L_Sensor)) {
                    motorA_con(-motor_speed); motorB_con(0); // 왼쪽 탈선 기미 보이면 조향 보정
                }
                else if (digitalRead(R_Sensor)) {
                    motorA_con(0); motorB_con(-motor_speed); // 오른쪽 탈선 기미 보이면 조향 보정
                }
                else {
                    motorA_con(-motor_speed); motorB_con(-motor_speed); // 똑바로 정렬되어 있으면 동시 후진
                }
            }
            // ---- [B 구역: 지정 거리보다 멀므로 '전진'해야 하는 상황] ----
            else if (current_distance > (target_distance + margin)) 
            {
                // 전진 중 책의 정석 라인트레이싱 알고리즘을 적용해 선을 타고 전진
                if (digitalRead(L_Sensor)) {
                    motorA_con(motor_speed); motorB_con(-(motor_speed)); // 왼쪽으로 치우치면 우회전 보정
                }
                else if (digitalRead(R_Sensor)) {
                    motorA_con(-(motor_speed)); motorB_con(motor_speed); // 오른쪽으로 치우치면 좌회전 보정
                }
                else {
                    motorA_con(120); motorB_con(120); // 가운데 정렬 상태면 라인 따라 똑바로 전진
                }
            }
            // ---- [C 구역: 목표 거리에 정확히 안착한 상황] ----
            else 
            {
                motorA_con(0); motorB_con(0); // 제자리 정지 및 대기
            }
        }
        else {
            motorA_con(0); motorB_con(0); // 센서 범위 이탈 시 안전 정지
        }
    }
    
    delay(20); 
}

// B-LUX I2C 조도센서 데이터 읽기 함수
int read_smart_lux(void)
{
    Wire.beginTransmission(SENSOR_I2C_ADDR);
    Wire.write(0x10); 
    if (Wire.endTransmission() != 0) return -1; 
    
    delay(20); 
    Wire.requestFrom(SENSOR_I2C_ADDR, 2); 
    if (Wire.available() >= 2) {
        byte high = Wire.read();
        byte low = Wire.read();
        int raw_lux = (high << 8) | low; 
        return raw_lux / 1.2; 
    }
    return 0;
}

// 초음파 거리 측정 함수
int read_ultasonic(void) 
{
    digitalWrite(trig, LOW); delayMicroseconds(2);
    digitalWrite(trig, HIGH); delayMicroseconds(10);
    digitalWrite(trig, LOW);
    
    long duration = pulseIn(echo, HIGH, 30000); 
    if (duration == 0) return 0; 
    
    return (duration * 0.034 / 2);
}

// 모터 A 제어 함수 (라인트레이싱용 개별 제어)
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

// 모터 B 제어 함수 (라인트레이싱용 개별 제어)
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


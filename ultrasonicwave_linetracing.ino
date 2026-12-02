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

// 초음파 센서 핀 설정
#define echo 6           
#define trig 7           

// 주소 자동 스캔으로 찾아낸 B-LUX 센서의 진짜 고유 I2C 주소 반영
const int SENSOR_I2C_ADDR = 0x23; 

// 검증된 모터 정방향 벡터 및 천천히 속도(150) 설정
int motorA_vector = 0;  
int motorB_vector = 0;  
int motor_speed = 150; 

int target_distance = 0;          // 자율 제어 목표 거리 (0이면 대기 상태)
unsigned long last_send_time = 0; // 스마트폰으로 조도 데이터 전송할 타이밍 변수

int read_ultasonic(void);
int read_smart_lux(void); 
void motor_con(int M1, int M2); 

void setup() 
{
    // 핀 출력/입력 설정
    pinMode(EA, OUTPUT);    pinMode(EB, OUTPUT);
    pinMode(M_IN1, OUTPUT); pinMode(M_IN2, OUTPUT);
    pinMode(M_IN3, OUTPUT); pinMode(M_IN4, OUTPUT);
    pinMode(trig, OUTPUT);  pinMode(echo, INPUT);
    
    motor_con(0, 0); // 초기 정지 상태로 대기

    BTSerial.begin(9600); // 블루투스 구동
    Wire.begin();         // I2C 통신 시작
}

void loop() 
{
    // 1. 스마트폰 앱(Giristudio)에서는 오직 거리 지정 및 비상 정지 신호만 받습니다.
    if (BTSerial.available()) 
    {
        char cmd = BTSerial.read(); 
        
        switch (cmd) 
        {
            case '1': target_distance = 25;  break; // 25cm 유지 자율주행 시작
            case '2': target_distance = 50;  break; // 50cm 유지 자율주행 시작
            case '3': target_distance = 75;  break; // 75cm 유지 자율주행 시작
            case '4': target_distance = 100; break; // 100cm 유지 자율주행 시작
            case 'S': // 비상 정지 및 자율주행 모드 해제
                target_distance = 0;
                motor_con(0, 0);
                break;
        }
    }

    // 2. 0.5초(500ms)마다 B-LUX 센서가 측정한 정밀 밝기(Lux) 값을 스마트폰 터미널로 전송
    if (millis() - last_send_time >= 500) 
    {
        int lux_val = read_smart_lux(); 
        
        BTSerial.print("Smart Lux: ");
        BTSerial.println(lux_val); 
        
        last_send_time = millis();
    }

    // 3. 목표 거리가 지정되었을 때만 초음파 센서 기반 실시간 주행 자율 작동
    if (target_distance > 0) 
    {
        int current_distance = read_ultasonic(); // 현재 벽과의 거리 측정
        int margin = 3;                          // 오차 허용 범위 (±3cm)

        if (current_distance > 2 && current_distance < 150) 
        {
            if (current_distance < (target_distance - margin)) {
                // 지정한 거리보다 벽이 가까워지면 알아서 '후진'
                motor_con(-motor_speed, -motor_speed); 
            }
            else if (current_distance > (target_distance + margin)) {
                // 지정한 거리보다 벽이 멀어지면 알아서 '전진'
                motor_con(motor_speed, motor_speed);   
            }
            else {
                // 목표 범위 안착 시 똑똑하게 제자리 정지
                motor_con(0, 0);                       
            }
        }
        else {
            // 벽 인식을 놓치거나 이상 수치 감지 시 안전 정지
            motor_con(0, 0); 
        }
    }
    
    delay(20); 
}

// B-LUX I2C 조도센서 데이터 읽기 함수 (BH1750 표준 데이터 요청 규격 최적화)
int read_smart_lux(void)
{
    Wire.beginTransmission(SENSOR_I2C_ADDR);
    Wire.write(0x10); // 연속 고해상도 모드 명령 코드 전송
    if (Wire.endTransmission() != 0) return -1; // 통신 에러 시 -1 반환
    
    delay(20); // 센서가 광량을 변환할 수 있도록 미세 딜레이
    
    Wire.requestFrom(SENSOR_I2C_ADDR, 2); 
    if (Wire.available() >= 2) {
        byte high = Wire.read();
        byte low = Wire.read();
        int raw_lux = (high << 8) | low; 
        return raw_lux / 1.2; // BH1750 칩셋 특성상 정확한 표준 Lux 단위로 환산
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

// 디지털 전력 모터 구동 함수 (오류가 났던 라인을 말끔하게 지우고 수정했습니다)
void motor_con(int M1, int M2)     
{
    if (M1 > 0) {
        analogWrite(EA, M1); digitalWrite(M_IN1, motorA_vector); digitalWrite(M_IN2, !motorA_vector);
    }
    else if (M1 < 0) {
        analogWrite(EA, abs(M1)); digitalWrite(M_IN1, !motorA_vector); digitalWrite(M_IN2, motorA_vector);
    }
    else {
        digitalWrite(EA, LOW); digitalWrite(M_IN1, LOW); digitalWrite(M_IN2, LOW);
    }

    if (M2 > 0) {
        analogWrite(EB, M2); digitalWrite(M_IN3, motorB_vector); digitalWrite(M_IN4, !motorB_vector);
    }
    else if (M2 < 0) {
        analogWrite(EB, abs(M2)); digitalWrite(M_IN3, !motorB_vector); digitalWrite(M_IN4, motorB_vector);
    }
    else {
        digitalWrite(EB, LOW); digitalWrite(M_IN3, LOW); digitalWrite(M_IN4, LOW);
    }
}


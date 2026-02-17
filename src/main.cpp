#include <Arduino.h>
#include <SoftwareSerial.h>
#include <sendATCommand.h>

SoftwareSerial gpsSerial;

// ******************** 全局变量 ********************
String imei = ""; // IMEI号
String longitude = ""; // 经度
String height = ""; // 高度
String latitude = ""; // 纬度
String url = "httpbin.org/post"; // 服务器URL
int port = 80; // 服务器端口

// ******************** 功能函数 ********************
// 获取IMEI号
String getIMEI() {
  String response = sendATCommand("ATI","获取IMEI");

  int imeiIndex = response.indexOf("IMEI: ");
  if (imeiIndex != -1) {
    String imeiLine = response.substring(imeiIndex);
    int endIndex = imeiLine.indexOf('\n');
    // String imei;
    if (endIndex != -1) {
      imei = imeiLine.substring(6, endIndex);
    } else {
      imei = imeiLine.substring(6);
    }
    imei.trim();
    if (imei.length() > 0) {
      Serial.println("[成功✅]" + imei);
      Serial.println();
    } else {
      Serial.println("[失败❌] 未提取到IMEI号");
      Serial.println();
    }
  }
  return imei;
}

// 获取经纬度
void getLocation() {
  String response = sendATCommand("AT+GPSST","获取定位信息",5000);
  int locationIndex = response.indexOf("+GPSST: ");
  if (locationIndex != -1) {
    String locationLine = response.substring(locationIndex);
    int endIndex = locationLine.indexOf("\n");
    String result;
    if(endIndex != -1) {
      result = locationLine.substring(8, endIndex);
    } else {
      result = locationLine.substring(8);
    } 
    result.replace(" ", "");
    String fields[10];
    int fieldIndex = 0;
    int startIndex = 0;
    
    // 分割字符串
    for (unsigned int i = 0; i < result.length() && fieldIndex < 10; i++) {
      if (result.charAt(i) == ',' || result.charAt(i) == ';') {
        fields[fieldIndex] = result.substring(startIndex, i);
        fieldIndex++;
        startIndex = i + 1;
      }
    }
    
    // 提取经纬度，高度
    longitude = fields[2];  // 第3个字段
    height = fields[3];  // 第4个字段
    latitude = fields[4];   // 第5个字段
    
    Serial.println("[经度] " + longitude);
    Serial.println("[高度] " + height);
    Serial.println("[纬度] " + latitude);
    Serial.println();
    if (result.length() > 0) {
      Serial.println("[定位成功✅] 经度:" + String(longitude) + " 高度:" + String(height) + " 纬度:" + String(latitude));
      Serial.println();
    } else {
      Serial.println("[定位失败❌] 未提取到定位信息");
      Serial.println();
    }
  }
}

// 发送数据到服务器
void sendDataToServer(String data) {
  sendATCommand("AT$HTTPOPEN","打开HTTP连接");
  sendATCommand("AT$HTTPPARA=" + url + "," + port + ",","设置POST请求参数");
  // 设置请求头
  sendATCommand("AT$HTTPRQH=Content-Type,text/plain","设置请求头");
  sendATCommand("AT$HTTPRQH=Content-Length:," + String(data.length()),"设置请求头");
  // 设置请求体
  sendATCommand("AT$HTTPDATAEX=" + String(data.length()) + "," + data,"设置请求体");
  // 发送请求
  sendATCommand("AT$HTTPACTION=3","发送请求",5000);
  // 关闭连接
  sendATCommand("AT$HTTPCLOSE","关闭HTTP连接",5000);
}

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(115200, SWSERIAL_8N1, D2, D1, false, 800);
  
  // 等待串口就绪
  delay(10000);
  
  // 测试设备连接
  sendATCommand("AT","测试设备连接");
  // 获取设备信息
  sendATCommand("ATI","获取设备信息");
  // 获取IMEI号
  imei = getIMEI();
  // 打开gps模块
  sendATCommand("AT+MGPSC=1","开启gps模块",5000);
  // 关闭NMEA输出
  sendATCommand("AT+MGPSGET=0","关闭NMEA输出");
  // 模块休眠
  // sendATCommand("AT+SYSSLEEP=1","模块自动休眠模式");
}

void loop() {
  // 获取定位信息
  getLocation();
  
  // 发送定位信息到服务器
  sendDataToServer(  imei + "&" + longitude + "&" + height + "&" + latitude );
  
  delay(30000);
}
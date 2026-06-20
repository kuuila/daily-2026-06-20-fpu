// Fermi-Pasta-Ulam-Tsingou Problem (1955)
// 非线性弹簧链的回归现象 - 挑战能量均分定理
// 物理学四大噩梦之一：FPU回归
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <iostream>
#include <iomanip>

using namespace std;

const int N = 32;           // 32个质量点
const double K = 1.0;       // 线性刚度
const double ALPHA = 0.25;  // 非线性系数 (FPU-α模型)
const double M = 1.0;       // 质量
const double DT = 0.005;    // 时间步
const int STEPS = 80000;    // 总步数 (~400个周期)

int main() {
    vector<double> x(N+2, 0), v(N+2, 0), a(N+2, 0);
    
    // 初始激发：只给第2个模式能量（k=1，正弦波型）
    for (int i = 1; i <= N; ++i) {
        double phi = M_PI * i / (N + 1);
        x[i] = 0.5 * sin(phi);  // 第一模态 (k=1)
        // x[i] = 0.5 * sin(phi) + 0.1 * sin(3*phi); // 混合模态
    }
    
    // 固定边界条件
    x[0] = x[N+1] = 0;
    
    sf::RenderWindow window(sf::VideoMode(1200, 700), "Fermi-Pasta-Ulam-Tsingou 回归", sf::Style::Close);
    window.setFramerateLimit(60);
    
    sf::Font font;
    if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf")) {
        // 尝试其他字体
        font.loadFromFile("/usr/share/fonts/truetype/freefont/FreeMono.ttf");
    }
    
    sf::Text titleText("FPU α-模型: α=" + to_string(ALPHA) + " | N=" + to_string(N), font, 18);
    titleText.setPosition(20, 10);
    titleText.setFillColor(sf::Color::White);
    
    sf::Text infoText("[能量回归现象演示] 初始能量集中于第1模态，观察准周期回归", font, 14);
    infoText.setPosition(20, 38);
    infoText.setFillColor(sf::Color(180, 180, 180));
    
    // 记录初始位置用于计算回归
    vector<double> x0(N+2, 0);
    for (int i = 1; i <= N; ++i) x0[i] = x[i];
    
    // 记录模式能量
    vector<double> E_mode(5, 0); // 前5个模态的能量
    vector<vector<double>> mode_history;
    int record_interval = 100;
    int sample_count = 0;
    
    sf::VertexArray energyCurve(sf::LineStrip, 0);
    
    bool recording = true;
    int step = 0;
    
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
        }
        
        // Verlet积分
        for (int i = 1; i <= N; ++i) {
            double dx1 = x[i] - x[i-1];
            double dx2 = x[i+1] - x[i];
            // 非线性弹簧力: F = K*(dx + ALPHA*dx^2)
            a[i] = K * dx1 * (1 + ALPHA * dx1) - K * dx2 * (1 + ALPHA * dx2 * dx2);
            a[i] /= M;
        }
        
        for (int i = 1; i <= N; ++i) {
            v[i] += a[i] * DT;
            x[i] += v[i] * DT;
        }
        step++;
        
        // 每100步记录一次前5个模态的能量
        if (step % record_interval == 0) {
            vector<double> mode_amps(5, 0);
            double E_total = 0;
            
            for (int k = 0; k < 5; ++k) {
                double lambda_k = M_PI * (k + 1) / (N + 1);
                for (int i = 1; i <= N; ++i) {
                    double phi = lambda_k * i;
                    mode_amps[k] += 2.0 * x[i] * sin(phi);
                }
                E_mode[k] = 0.5 * M * mode_amps[k] * mode_amps[k]; // 简正模式振幅^2
                E_total += E_mode[k];
            }
            
            if (sample_count == 0) {
                for (int k = 0; k < 5; ++k) E_mode[k] = E_total / 5.0; // 归一化
            }
            
            mode_history.push_back(mode_amps);
            if (mode_history.size() > 800) mode_history.erase(mode_history.begin());
            sample_count++;
        }
        
        // 计算与初始态的关联（回归度）
        double correlation = 0;
        for (int i = 1; i <= N; ++i) {
            correlation += x[i] * x0[i];
        }
        double x0_sq = 0;
        for (int i = 1; i <= N; ++i) x0_sq += x0[i] * x0[i];
        if (x0_sq > 1e-10) correlation /= sqrt(x0_sq);
        correlation = (correlation + 1) * 0.5; // 归一化到[0,1]
        
        // 绘制
        window.clear(sf::Color(10, 10, 20));
        
        // 左半边：弹簧链位移可视化
        {
            sf::RectangleShape bg(sf::Vector2f(580, 400));
            bg.setPosition(10, 70);
            bg.setFillColor(sf::Color(20, 20, 35));
            bg.setOutlineThickness(1);
            bg.setOutlineColor(sf::Color(60, 60, 80));
            window.draw(bg);
            
            // 绘制弹簧链
            double chainX = 50;
            double chainY = 270;
            double spacing = 500.0 / (N + 1);
            
            for (int i = 1; i <= N; ++i) {
                double displayX = chainX + i * spacing;
                double displayY = chainY - x[i] * 60; // 位移放大60倍
                
                // 质量点
                sf::CircleShape mass(4);
                mass.setPosition(displayX - 4, displayY - 4);
                double hue = fmod(x[i] * 200 + 180, 360);
                mass.setFillColor(sf::Color(80 + int(x[i] * 100), 
                                           150 + int(x[i] * 50), 
                                           255 - int(x[i] * 80)));
                window.draw(mass);
                
                // 弹簧连接
                if (i < N) {
                    sf::Vertex line[] = {
                        sf::Vertex(sf::Vector2f(displayX, displayY)),
                        sf::Vertex(sf::Vector2f(displayX + spacing, chainY - x[i+1] * 60))
                    };
                    window.draw(line, 2, sf::Lines);
                }
            }
            
            // 初始位置虚线
            for (int i = 1; i <= N; ++i) {
                double displayX = chainX + i * spacing;
                sf::Vertex line[] = {
                    sf::Vertex(sf::Vector2f(displayX, chainY - 5), sf::Color(80, 80, 80)),
                    sf::Vertex(sf::Vector2f(displayX, chainY + 5), sf::Color(80, 80, 80))
                };
                window.draw(line, 2, sf::Lines);
            }
            
            sf::Text chainLabel("弹簧链位移 (N=" + to_string(N) + ")", font, 12);
            chainLabel.setPosition(20, 480);
            chainLabel.setFillColor(sf::Color(150, 150, 150));
            window.draw(chainLabel);
        }
        
        // 右半边：模态能量演化图
        {
            sf::RectangleShape bg(sf::Vector2f(580, 400));
            bg.setPosition(610, 70);
            bg.setFillColor(sf::Color(20, 20, 35));
            bg.setOutlineThickness(1);
            bg.setOutlineColor(sf::Color(60, 60, 80));
            window.draw(bg);
            
            if (mode_history.size() > 2) {
                // 绘制前5个模态的能量历史
                sf::Color modeColors[] = {
                    sf::Color(255, 80, 80),   // 红
                    sf::Color(255, 200, 80),  // 橙
                    sf::Color(80, 255, 80),   // 绿
                    sf::Color(80, 200, 255),  // 青
                    sf::Color(200, 80, 255)   // 紫
                };
                
                for (int k = 0; k < 5; ++k) {
                    sf::VertexArray curve(sf::LineStrip, 0);
                    for (size_t j = 0; j < mode_history.size(); ++j) {
                        double ex = 630 + j * (550.0 / mode_history.size());
                        double ey = 450 - mode_history[j][k] * 150;
                        ey = max(90.0, min(450.0, ey));
                        curve.append(sf::Vertex(sf::Vector2f(ex, ey), modeColors[k]));
                    }
                    window.draw(curve);
                }
                
                // 图例
                for (int k = 0; k < 5; ++k) {
                    sf::CircleShape dot(4);
                    dot.setPosition(620 + k * 100, 85);
                    dot.setFillColor(modeColors[k]);
                    window.draw(dot);
                    
                    sf::Text lbl("模式" + to_string(k+1), font, 11);
                    lbl.setPosition(630 + k * 100, 82);
                    lbl.setFillColor(modeColors[k]);
                    window.draw(lbl);
                }
            }
            
            sf::Text energyLabel("前5个简正模式振幅演化", font, 12);
            energyLabel.setPosition(620, 480);
            energyLabel.setFillColor(sf::Color(150, 150, 150));
            window.draw(energyLabel);
        }
        
        // 底部：回归度曲线
        {
            sf::RectangleShape bg(sf::Vector2f(1180, 100));
            bg.setPosition(10, 580);
            bg.setFillColor(sf::Color(15, 15, 25));
            bg.setOutlineThickness(1);
            bg.setOutlineColor(sf::Color(50, 50, 70));
            window.draw(bg);
            
            // 关联度曲线（基于x0）
            if (step % 50 == 0 && step > 0) {
                static vector<double> corr_history;
                corr_history.push_back(correlation);
                if (corr_history.size() > 500) corr_history.erase(corr_history.begin());
                
                sf::VertexArray curve(sf::LineStrip, 0);
                for (size_t j = 0; j < corr_history.size(); ++j) {
                    double ex = 20 + j * (1160.0 / max(1, (int)corr_history.size() - 1));
                    double ey = 660 - corr_history[j] * 80;
                    curve.append(sf::Vertex(sf::Vector2f(ex, ey), sf::Color(255, 120, 180)));
                }
                window.draw(curve);
            }
            
            sf::Text corrLabel("回归度 (与初始态关联) = " + to_string(correlation).substr(0,6), font, 12);
            corrLabel.setPosition(20, 555);
            corrLabel.setFillColor(sf::Color(255, 200, 220));
            window.draw(corrLabel);
            
            sf::Text stepLabel("t = " + to_string(step * DT).substr(0,8) + " | 步数: " + to_string(step), font, 12);
            stepLabel.setPosition(600, 555);
            stepLabel.setFillColor(sf::Color(150, 150, 150));
            window.draw(stepLabel);
        }
        
        window.draw(titleText);
        window.draw(infoText);
        window.display();
    }
    
    return 0;
}

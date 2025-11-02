#include "impls.h"
#include <algorithm>

float compute_iou(const cv::Rect& a, const cv::Rect& b) {
    /**
     * 要求：
     *      有一个重要的指标叫做“交并比”，简称“IOU”，可以用于衡量
     * 两个矩形的重合程度，本练习要求自行学习交并比的计算方式，计算输入
     * 的两个矩形的交并比。
     * 
     * 提示：
     * (1) 注意OpenCV中规定的xy坐标系方向跟平常的xy坐标系不一样。
     * (2) 注意矩形的x, y, width, height四个属性在坐标系内的含义。
     * (3) 注意分母不要除以0（不过我们不会测试这一点）
     * 
     * 通过条件：
     * 运行测试点，显示通过就行，不通过会告诉你哪一组矩形错了。
    */
    // IMPLEMENT YOUR CODE HERE
    
    // 若有任一矩形面积为 0，直接返回 0
    if (a.width <= 0 || a.height <= 0 || b.width <= 0 || b.height <= 0) {
        return 0.f;
    }

    // 1) 交集的边界
    int left   = std::max(a.x,               b.x);
    int top    = std::max(a.y,               b.y);
    int right  = std::min(a.x + a.width,     b.x + b.width);
    int bottom = std::min(a.y + a.height,    b.y + b.height);

    // 2) 交集的宽高（注意不相交时要钳到 0）
    int inter_w = std::max(0, right - left);
    int inter_h = std::max(0, bottom - top);
    int inter_area = inter_w * inter_h;

    // 3) 两个矩形自身面积
    int area_a = a.width * a.height;
    int area_b = b.width * b.height;

    // 4) 并集面积 = 各自面积之和 - 交集面积
    int union_area = area_a + area_b - inter_area;
    if (union_area == 0) return 0.f;  // 极端防护

    // 5) IoU
    return static_cast<float>(inter_area) / static_cast<float>(union_area);
}

   

#include "impls.h"


std::pair<cv::Rect, cv::RotatedRect> get_rect_by_contours(const cv::Mat& input) {
    /**
     * 要求：
     * 使用findCountours函数找出输入图像（彩色图像）中的矩形轮廓，并且返回它的外接矩形，以及
     * 最小面积外接矩形。所需要的函数自行查找。
     * 
     * 通过条件：
     * 运行测试点，你找到的矩形跟答案一样就行。
    */
    std::pair<cv::Rect, cv::RotatedRect> res;
    // IMPLEMENT YOUR CODE HERE
    // 1) 基本健壮性：空图直接返回空矩形
if (input.empty()) {
    return res; // res 默认就是空
}

// 2) 预处理：灰度化 + OTSU 二值化
cv::Mat src = input.clone(), gray, bin;
if (src.channels() == 3 || src.channels() == 4) {
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
} else {
    gray = src;
}
cv::threshold(gray, bin, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

// 3) 让“前景=白，背景=黑”；若白像素占比>50%，说明可能反了，取反
if (cv::countNonZero(bin) > static_cast<int>(bin.total() * 0.5)) {
    cv::bitwise_not(bin, bin);
}

// 4) 找轮廓：只取外轮廓（我们要的是每个目标的外边界）
std::vector<std::vector<cv::Point>> contours;
cv::findContours(bin.clone(), contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

// 5) 若没有轮廓，返回空
if (contours.empty()) {
    return res;
}

// 6) 选一个“代表性轮廓”——这里按面积取最大的那个
size_t best_idx = 0;
double best_area = -1.0;
for (size_t i = 0; i < contours.size(); ++i) {
    double a = std::fabs(cv::contourArea(contours[i]));
    if (a > best_area) {
        best_area = a;
        best_idx = i;
    }
}

// 7) 计算两个矩形：外接矩形（不旋转）+ 最小外接矩形（可旋转）
cv::Rect bbox = cv::boundingRect(contours[best_idx]);      // 轴对齐矩形
cv::RotatedRect minbox = cv::minAreaRect(contours[best_idx]); // 旋转矩形

// 8) 打包返回
res = {bbox, minbox};


    return res;
}
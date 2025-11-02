#include "impls.h"


std::vector<std::vector<cv::Point>> find_contours(const cv::Mat& input) {
    /**
     * 要求：
     * 使用cv::findContours函数，从输入图像（3个通道）中找出所有的最内层轮廓。
     * 将它们保存起来作为函数返回值就行。contours的中文意思就是轮廓。
     * 
     * 提示：
     * 1. 使用cv::imshow来查看输入图像。
     * 2. 使用cv::drawContours来在一张图上绘制轮廓。
     * 3. 直接使用原图一般而言不利于轮廓的寻找，可以做一些简单的处理。
     * 4. findContours函数可以返回轮廓的层次结构，理解层次结构的保存方式并使用它（重点）。
     * 
     * 通过条件：
     * 运行测试点，你找到的轮廓与答案的轮廓一样就行。
     */
    
    std::vector<std::vector<cv::Point>> res;
    // IMPLEMENT YOUR CODE HERE
    cv::Mat src = input.clone();

    cv::imshow("input", src);
    cv::waitKey(1);


    //  灰度化（若已是单通道则原样）
cv::Mat gray;
if (src.channels() == 3 || src.channels() == 4) {
    cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
} else {
    gray = src.clone();
}

//  二值化（阈值法，背景为黑、前景为白，便于找轮廓）
cv::Mat bin;
cv::threshold(gray, bin, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

// 调试看看
cv::imshow("binary", bin);
cv::waitKey(1);


    //  让前景为白、背景为黑（findContours 以非零像素为前景）
// 如果白点过多，说明可能反了，就翻转一下
if (cv::countNonZero(bin) > (int)(bin.total() * 0.5)) {
    cv::bitwise_not(bin, bin);
}

// --- 查找轮廓（取完整层级）---
std::vector<std::vector<cv::Point>> contours;
std::vector<cv::Vec4i> hierarchy;
cv::findContours(
    bin.clone(),              // 注意：findContours会改图，传副本
    contours,
    hierarchy,
    cv::RETR_TREE,            // 要层级
    cv::CHAIN_APPROX_SIMPLE
);

// --- 过滤：只要最里层的3个框 ---
std::vector<std::vector<cv::Point>> keep;
const double minArea = 50.0;  // 按需要微调，或用 0.001 * bin.total()

for (size_t i = 0; i < contours.size(); ++i) {
    const auto &h = hierarchy[i];  // [next, prev, child, parent]

    // 1) 叶子：没有孩子
    if (h[2] != -1) continue;

    // 2) 不是根：有父亲（排除整幅外框）
    if (h[3] == -1) continue;

    // 3) 面积过滤（去小噪声）
    if (cv::contourArea(contours[i]) < minArea) continue;

    // 4) 不贴边（防止外框或触边形状混进来）
    cv::Rect r = cv::boundingRect(contours[i]);
    if (r.x <= 0 || r.y <= 0 ||
        r.br().x >= bin.cols - 1 || r.br().y >= bin.rows - 1)
        continue;

    keep.push_back(contours[i]);
}

// --- 可视化（可选，调试用）---
cv::Mat vis;
if (src.channels() == 1) cv::cvtColor(src, vis, cv::COLOR_GRAY2BGR);
else vis = src.clone();
cv::drawContours(vis, keep, -1, cv::Scalar(0,0,255), 2);
cv::imshow("contours", vis);
cv::waitKey(1);

// --- 返回给测试程序 ---
res = keep;
return res;

}
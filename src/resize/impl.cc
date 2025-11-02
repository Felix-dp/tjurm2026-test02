#include "impls.h"


cv::Mat my_resize(const cv::Mat& input, float scale) {
    /**
     * 要求：
     *      实现resize算法，只能使用基础的语法，比如说for循环，Mat的基本操作。不能
     * 用cv::resize。resize算法的内容自行查找学习，不是很难。
     * 
     * 提示：
     * 无。
     * 
     * 通过条件：
     * 运行测试点，你的结果跟答案长的差不多就行。
     */
    int new_rows = input.rows * scale, new_cols = input.cols * scale;
    // IMPLEMENT YOUR CODE HERE
  // 健壮性
if (scale <= 0.f || input.empty()) {
    return input.clone();
}

new_rows = std::max(1, new_rows);
new_cols = std::max(1, new_cols);

cv::Mat out(new_rows, new_cols, input.type());

const int H = input.rows, W = input.cols;
const bool is_color = (input.channels() == 3);
const float inv = 1.0f / scale; // 统一用逆比例映射

for (int y = 0; y < new_rows; ++y) {
    float src_y = y * inv;
    int y0 = static_cast<int>(std::floor(src_y));
    int y1 = std::min(y0 + 1, H - 1);
    float dy = src_y - y0;
    float wy0 = 1.f - dy, wy1 = dy;

    for (int x = 0; x < new_cols; ++x) {
        float src_x = x * inv;
        int x0 = static_cast<int>(std::floor(src_x));
        int x1 = std::min(x0 + 1, W - 1);
        float dx = src_x - x0;
        float wx0 = 1.f - dx, wx1 = dx;

        if (is_color) {
            const cv::Vec3b& Q00 = input.at<cv::Vec3b>(y0, x0);
            const cv::Vec3b& Q01 = input.at<cv::Vec3b>(y0, x1);
            const cv::Vec3b& Q10 = input.at<cv::Vec3b>(y1, x0);
            const cv::Vec3b& Q11 = input.at<cv::Vec3b>(y1, x1);

            cv::Vec3f top    = Q00 * wx0 + Q01 * wx1;   // 横向插值（y=y0）
            cv::Vec3f bottom = Q10 * wx0 + Q11 * wx1;   // 横向插值（y=y1）
            cv::Vec3f val    = top * wy0 + bottom * wy1; // 纵向再插值

            cv::Vec3b pix;
            for (int c = 0; c < 3; ++c) {
                float v = std::round(val[c]);
                pix[c] = static_cast<uchar>(std::min(255.f, std::max(0.f, v)));
            }
            out.at<cv::Vec3b>(y, x) = pix;
        } else {
            // 灰度
            uchar Q00 = input.at<uchar>(y0, x0);
            uchar Q01 = input.at<uchar>(y0, x1);
            uchar Q10 = input.at<uchar>(y1, x0);
            uchar Q11 = input.at<uchar>(y1, x1);

            float top    = Q00 * wx0 + Q01 * wx1;
            float bottom = Q10 * wx0 + Q11 * wx1;
            float val    = top * wy0 + bottom * wy1;

            int v = static_cast<int>(std::round(val));
            out.at<uchar>(y, x) = static_cast<uchar>(std::min(255, std::max(0, v)));
        }
    }
}

// 注意：把你文件最后那句占位的 zeros 返回删掉/替换掉
return out;


    
}
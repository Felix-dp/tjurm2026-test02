#include <iostream>
#include <opencv2/opencv.hpp>
#include <opencv2/calib3d.hpp>   // <<< 必须：solvePnP / projectPoints 在这里

// 统一角度到 [0,180)
static float normalizeAngle(float a) {
    while (a < 0) a += 180.f;
    while (a >= 180) a -= 180.f;
    return a;
}

int main(int argc, char** argv) {
    std::string path = (argc >= 2) ? argv[1] : "data/light_3.jpg";
    cv::Mat src = cv::imread(path);
    if (src.empty()) {
        std::cerr << "[ERROR] Cannot read image: " << path << std::endl;
        return -1;
    }

    std::cout << "[INFO] Input size = " << src.cols << "x" << src.rows << std::endl;

    // ========== 1. 颜色过滤（蓝 + 青蓝） ==========
    cv::Mat hsv, mask1, mask2, maskBlue, maskBright, binColor;
    cv::cvtColor(src, hsv, cv::COLOR_BGR2HSV);

    // 蓝色 & 青蓝：H [80,140]，S 降低下限到20防止中心“被判白”
    cv::inRange(hsv, cv::Scalar(80, 20, 100), cv::Scalar(110, 255, 255), mask1);
    cv::inRange(hsv, cv::Scalar(110, 20, 100), cv::Scalar(140, 255, 255), mask2);
    cv::bitwise_or(mask1, mask2, maskBlue);

    // 亮度：V 通道 > 140 即算亮
    std::vector<cv::Mat> ch; cv::split(hsv, ch);
    cv::threshold(ch[2], maskBright, 140, 255, cv::THRESH_BINARY);

    // 综合掩码：蓝色 AND 亮
    cv::bitwise_and(maskBlue, maskBright, binColor);

    // 形态学闭操作：填实中心、连通边缘
    cv::Mat k7 = cv::getStructuringElement(cv::MORPH_RECT, {7,7});
    cv::morphologyEx(binColor, binColor, cv::MORPH_CLOSE, k7, {-1,-1}, 2);

    // 保存调试图
    cv::imwrite("debug_maskBlue.jpg", maskBlue);
    cv::imwrite("debug_maskBright.jpg", maskBright);
    cv::imwrite("debug_bin_color.jpg", binColor);

    // ========== 2. 轮廓提取 ==========
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binColor, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::RotatedRect> lights;
    cv::Mat vis = src.clone();

    // ========== 3. 灯条几何筛选 ==========
    const float minHeightFrac = 0.15f;   // 高度 ≥ 图像高度 15%
    const float minRatio = 3.0f;         // 细长比 ≥ 3
    const float vertTolDeg = 25.f;       // 与竖直方向角度偏差 ≤ 25°

    for (auto &c : contours) {
        if (c.size() < 5) continue;
        cv::RotatedRect rect = cv::minAreaRect(c);
        float w = std::min(rect.size.width, rect.size.height);
        float h = std::max(rect.size.width, rect.size.height);
        float ratio = h / (w + 1e-5f);
        float area = w * h;

        float ang = rect.angle;
        if (rect.size.width < rect.size.height) ang += 90.f;
        ang = normalizeAngle(ang);
        float off = std::abs(90.f - ang);

        // 过滤条件
        if (h < src.rows * minHeightFrac) continue;
        if (ratio < minRatio) continue;
        if (off > vertTolDeg) continue;
        if (area < 40) continue;

        lights.push_back(rect);

        cv::Point2f pts[4]; rect.points(pts);
        for (int i = 0; i < 4; ++i)
            cv::line(vis, pts[i], pts[(i+1)%4], cv::Scalar(0,255,0), 2);
    }

    std::cout << "[INFO] light bar candidates kept = " << lights.size() << std::endl;
    cv::imshow("3_lightbars", vis);
    cv::imwrite("debug_lightbars.jpg", vis);

    // ========== 4. 若灯条 ≥2，则构造装甲板 ==========
    if (lights.size() >= 2) {
        // 找离中心最近的两条
        cv::Point2f imgC(src.cols/2.f, src.rows/2.f);
        std::sort(lights.begin(), lights.end(),
            [imgC](auto &a, auto &b){
                return cv::norm(a.center - imgC) < cv::norm(b.center - imgC);
            });
        cv::RotatedRect L = lights[0], R = lights[1];
        if (L.center.x > R.center.x) std::swap(L, R);

        cv::Point2f lp[4], rp[4];
        L.points(lp); R.points(rp);
        // 左右各取靠内两点
        std::vector<cv::Point2f> leftPts(lp, lp+4), rightPts(rp, rp+4);
        std::sort(leftPts.begin(), leftPts.end(), [](auto &a, auto &b){ return a.x > b.x; });
        std::sort(rightPts.begin(), rightPts.end(), [](auto &a, auto &b){ return a.x < b.x; });

        cv::Point2f lt = leftPts[0].y < leftPts[1].y ? leftPts[0] : leftPts[1];
        cv::Point2f lb = leftPts[0].y > leftPts[1].y ? leftPts[0] : leftPts[1];
        cv::Point2f rt = rightPts[0].y < rightPts[1].y ? rightPts[0] : rightPts[1];
        cv::Point2f rb = rightPts[0].y > rightPts[1].y ? rightPts[0] : rightPts[1];

        cv::Mat visArmor = src.clone();
        std::vector<cv::Point2f> armor = {lt, rt, rb, lb};
        for (int i = 0; i < 4; ++i)
            cv::line(visArmor, armor[i], armor[(i+1)%4], cv::Scalar(255,0,0), 2);

        cv::imshow("armor", visArmor);
        cv::imwrite("debug_armor.jpg", visArmor);
        std::cout << "[INFO] Armor drawn, 4 corners saved.\n";
        // ===== 5) PnP 位姿解算 =====
// 1) 物体坐标(以装甲板中心为原点，单位 mm)
const double W = 130.0;  // 宽
const double H = 50.0;   // 高
std::vector<cv::Point3d> obj = {
    {-W/2, -H/2, 0},   // 左上
    {+W/2, -H/2, 0},   // 右上
    {+W/2, +H/2, 0},   // 右下
    {-W/2, +H/2, 0}    // 左下
};

// 2) 像素坐标（要与上面顺序对应：lt, rt, rb, lb）
std::vector<cv::Point2d> img = {
    cv::Point2d(armor[0].x, armor[0].y),
    cv::Point2d(armor[1].x, armor[1].y),
    cv::Point2d(armor[2].x, armor[2].y),
    cv::Point2d(armor[3].x, armor[3].y)
};

// 3) 相机内参与畸变（按 PPT）
cv::Mat K = (cv::Mat_<double>(3,3) <<
    928.13, 0.0, 377.57,
    0.0, 930.13, 283.89,
    0.0, 0.0, 1.0);
cv::Mat D = (cv::Mat_<double>(1,5) <<
    -0.254, 0.569, 0.0036, -0.0010, -1.338);

// 4) solvePnP
cv::Mat rvec, tvec;
bool ok = cv::solvePnP(obj, img, K, D, rvec, tvec, false, cv::SOLVEPNP_ITERATIVE);

// 也可试: SOLVEPNP_ITERATIVE

if (ok) {
    // 距离（mm）
    double dist = cv::norm(tvec);
    // 简单 yaw/pitch（相机坐标系：x右 y下 z前）
    double yaw   = std::atan2(tvec.at<double>(0), tvec.at<double>(2)) * 180.0 / CV_PI;
    double pitch = std::atan2(-tvec.at<double>(1), tvec.at<double>(2)) * 180.0 / CV_PI;

    std::cout << "[POSE] tvec(mm) = [" << tvec.at<double>(0) << ", "
              << tvec.at<double>(1) << ", " << tvec.at<double>(2) << "]  "
              << "dist=" << dist << " mm, yaw=" << yaw << " deg, pitch=" << pitch << " deg\n";

    // 5) 在图上画坐标轴（X红、Y绿、Z蓝）
    std::vector<cv::Point3d> axis3 = {{40,0,0},{0,40,0},{0,0,40}};
    std::vector<cv::Point2d> axis2;
    cv::projectPoints(axis3, rvec, tvec, K, D, axis2);

    cv::Mat visPose = visArmor.clone();
    cv::Point2d c = (armor[0] + armor[1] + armor[2] + armor[3]) * (1.0/4.0);
    cv::line(visPose, c, axis2[0], cv::Scalar(0,0,255), 2);   // X
    cv::line(visPose, c, axis2[1], cv::Scalar(0,255,0), 2);   // Y
    cv::line(visPose, c, axis2[2], cv::Scalar(255,0,0), 2);   // Z
    cv::imshow("5_pose", visPose);
    cv::imwrite("debug_pose.jpg", visPose);
} else {
    std::cout << "[POSE] solvePnP failed.\n";
}

    } else {
        std::cout << "[WARN] fewer than 2 light bars after filtering.\n";
    }

    cv::waitKey(0);
    return 0;
}

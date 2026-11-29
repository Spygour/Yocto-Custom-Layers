#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct LetterboxInfo {
    float scale;
    int padX;
    int padY;
};

int main(int argc, char** argv)
{
    const std::string modelPath =
        "/usr/share/camera-test-app/best.onnx";

    constexpr int INPUT_SIZE = 640;
    constexpr float CONF_THRESHOLD = 0.25f;
    constexpr float NMS_THRESHOLD = 0.45f;

    try {
        // 1. Load the trained YOLOv8 ONNX model.
        cv::dnn::Net net = cv::dnn::readNetFromONNX(modelPath);

        if (net.empty()) {
            std::cerr << "Failed to load ONNX model: "
                      << modelPath << '\n';
            return 1;
        }

        // Run inference using OpenCV on the CPU.
        net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
        net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);

        std::cout << "Loaded model: " << modelPath << '\n';

        // 2. Open the camera.
        cv::VideoCapture camera(0);

        if (!camera.isOpened()) {
            std::cerr << "Could not open camera 0\n";
            return 1;
        }

        camera.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        camera.set(cv::CAP_PROP_FRAME_HEIGHT, 480);

        cv::Mat frame;

        // 3. Process camera frames.
        while (camera.read(frame)) {
            if (frame.empty())
                continue;

            const auto start = std::chrono::steady_clock::now();

            // 4. Letterbox: preserve aspect ratio and add padding.
            const float scale = std::min(
                static_cast<float>(INPUT_SIZE) / frame.cols,
                static_cast<float>(INPUT_SIZE) / frame.rows
            );

            const int resizedW =
                static_cast<int>(std::round(frame.cols * scale));
            const int resizedH =
                static_cast<int>(std::round(frame.rows * scale));

            const int padX = (INPUT_SIZE - resizedW) / 2;
            const int padY = (INPUT_SIZE - resizedH) / 2;

            cv::Mat resized;
            cv::resize(frame, resized,
                       cv::Size(resizedW, resizedH));

            cv::Mat input(
                INPUT_SIZE, INPUT_SIZE, CV_8UC3,
                cv::Scalar(114, 114, 114)
            );

            resized.copyTo(
                input(cv::Rect(padX, padY, resizedW, resizedH))
            );

            // 5. Convert BGR image to normalized RGB tensor.
            cv::Mat blob;
            cv::dnn::blobFromImage(
                input,
                blob,
                1.0 / 255.0,
                cv::Size(INPUT_SIZE, INPUT_SIZE),
                cv::Scalar(),
                true,   // Swap BGR to RGB
                false   // No crop
            );

            // 6. Run neural-network inference.
            net.setInput(blob);
            cv::Mat output = net.forward();

            // Expected raw YOLOv8 single-class output:
            // [1, 5, 8400] or [1, 8400, 5].
            //
            // Each candidate contains:
            // center_x, center_y, width, height, person_score.
            if (output.type() != CV_32F ||
                (output.dims != 2 && output.dims != 3)) {
                std::cerr << "Unexpected output tensor type or rank\n";
                break;
            }

            int numCandidates = 0;
            bool channelFirst = false;

            if (output.dims == 3) {
                const int dim1 = output.size[1];
                const int dim2 = output.size[2];

                if (dim1 == 5 && dim2 > 5) {
                    channelFirst = true;
                    numCandidates = dim2;
                } else if (dim2 == 5 && dim1 > 5) {
                    channelFirst = false;
                    numCandidates = dim1;
                } else {
                    std::cerr << "Unexpected YOLO output shape: "
                              << output.size[0] << " x "
                              << dim1 << " x " << dim2 << '\n';
                    break;
                }
            } else {
                const int dim0 = output.size[0];
                const int dim1 = output.size[1];

                if (dim0 == 5 && dim1 > 5) {
                    channelFirst = true;
                    numCandidates = dim1;
                } else if (dim1 == 5 && dim0 > 5) {
                    channelFirst = false;
                    numCandidates = dim0;
                } else {
                    std::cerr << "Unexpected YOLO output shape: "
                              << dim0 << " x " << dim1 << '\n';
                    break;
                }
            }

            const float* data = output.ptr<float>();

            auto valueAt = [&](int candidate, int channel) -> float {
                if (channelFirst) {
                    return data[channel * numCandidates + candidate];
                }
                return data[candidate * 5 + channel];
            };

            // 7. Decode detections and undo letterbox padding.
            std::vector<cv::Rect> boxes;
            std::vector<float> scores;

            for (int i = 0; i < numCandidates; ++i) {
                const float cx = valueAt(i, 0);
                const float cy = valueAt(i, 1);
                const float w  = valueAt(i, 2);
                const float h  = valueAt(i, 3);
                const float confidence = valueAt(i, 4);

                if (!std::isfinite(cx) || !std::isfinite(cy) ||
                    !std::isfinite(w) || !std::isfinite(h) ||
                    !std::isfinite(confidence)) {
                    continue;
                }

                if (confidence < CONF_THRESHOLD ||
                    w <= 0.0f || h <= 0.0f) {
                    continue;
                }

                // Model coordinates -> original frame coordinates.
                const float x1 = (cx - w * 0.5f - padX) / scale;
                const float y1 = (cy - h * 0.5f - padY) / scale;
                const float x2 = (cx + w * 0.5f - padX) / scale;
                const float y2 = (cy + h * 0.5f - padY) / scale;

                int left   = static_cast<int>(std::floor(x1));
                int top    = static_cast<int>(std::floor(y1));
                int right  = static_cast<int>(std::ceil(x2));
                int bottom = static_cast<int>(std::ceil(y2));

                // Clip boxes to the camera frame.
                left   = std::clamp(left,   0, frame.cols);
                top    = std::clamp(top,    0, frame.rows);
                right  = std::clamp(right,  0, frame.cols);
                bottom = std::clamp(bottom, 0, frame.rows);

                if (right <= left || bottom <= top)
                    continue;

                boxes.emplace_back(
                    left, top, right - left, bottom - top
                );
                scores.push_back(confidence);
            }

            // 8. Remove duplicate overlapping detections.
            std::vector<int> indices;
            cv::dnn::NMSBoxes(
                boxes, scores,
                CONF_THRESHOLD,
                NMS_THRESHOLD,
                indices
            );

            // 9. Draw the remaining person detections.
            for (int index : indices) {
                const cv::Rect& box = boxes[index];
                const float confidence = scores[index];

                cv::rectangle(
                    frame, box,
                    cv::Scalar(0, 255, 0), 2
                );

                const std::string label =
                    "person " +
                    cv::format("%.2f", confidence);

                int baseline = 0;
                const cv::Size textSize = cv::getTextSize(
                    label, cv::FONT_HERSHEY_SIMPLEX,
                    0.55, 1, &baseline
                );

                const int labelY =
                    std::max(0, box.y - textSize.height - 6);

                cv::rectangle(
                    frame,
                    cv::Point(box.x, labelY),
                    cv::Point(
                        std::min(frame.cols - 1,
                                 box.x + textSize.width + 6),
                        std::min(frame.rows - 1,
                                 labelY + textSize.height + baseline + 6)
                    ),
                    cv::Scalar(0, 255, 0),
                    cv::FILLED
                );

                cv::putText(
                    frame, label,
                    cv::Point(box.x + 3,
                              labelY + textSize.height + 3),
                    cv::FONT_HERSHEY_SIMPLEX,
                    0.55,
                    cv::Scalar(0, 0, 0),
                    1
                );
            }

            // 10. Display inference FPS.
            const auto end = std::chrono::steady_clock::now();
            const double elapsedMs =
                std::chrono::duration<double, std::milli>(
                    end - start
                ).count();

            const double fps =
                elapsedMs > 0.0 ? 1000.0 / elapsedMs : 0.0;

            cv::putText(
                frame,
                cv::format("Inference FPS: %.1f", fps),
                cv::Point(10, 25),
                cv::FONT_HERSHEY_SIMPLEX,
                0.7,
                cv::Scalar(0, 255, 255),
                2
            );

            cv::imshow("YOLOv8 Person Detection", frame);

            // Press Escape to exit.
            if (cv::waitKey(1) == 27)
                break;
        }

        camera.release();
        cv::destroyAllWindows();
    }
    catch (const cv::Exception& e) {
        std::cerr << "OpenCV error: " << e.what() << '\n';
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

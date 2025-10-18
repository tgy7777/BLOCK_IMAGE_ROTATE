#include <deque>
#include <iostream>
#include <fstream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <filesystem>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <memory>
#include <atomic>

namespace fs = std::filesystem;

constexpr int HEADER_SIZE = 54;
constexpr int CHANNELS = 3;
constexpr int BLOCK_ROWS = 15;
constexpr int BLOCK_COLS = 15;
constexpr double DEGREE = 150.0;
constexpr double PI = 3.141592653589793;

struct ImageTask {
    std::string filename;
    std::vector<unsigned char> data;
    int width = 0, height = 0, rowSize = 0, paddedSize = 0, offset = 0;
    unsigned char header[HEADER_SIZE]{};

    std::atomic<int> blocks_remaining{0};

    ImageTask() = default;

    ImageTask(ImageTask&& other) noexcept
        : filename(std::move(other.filename)),
          data(std::move(other.data)),
          width(other.width),
          height(other.height),
          rowSize(other.rowSize),
          paddedSize(other.paddedSize),
          offset(other.offset),
          blocks_remaining(other.blocks_remaining.load()) {
        std::memcpy(header, other.header, HEADER_SIZE);
    }

    ImageTask& operator=(ImageTask&& other) noexcept {
        if (this != &other) {
            filename = std::move(other.filename);
            data = std::move(other.data);
            width = other.width;
            height = other.height;
            rowSize = other.rowSize;
            paddedSize = other.paddedSize;
            offset = other.offset;
            blocks_remaining = other.blocks_remaining.load();
            std::memcpy(header, other.header, HEADER_SIZE);
        }
        return *this;
    }

    ImageTask(const ImageTask&) = delete;
    ImageTask& operator=(const ImageTask&) = delete;
};

struct BlockTask {
    std::shared_ptr<ImageTask> task;
    int bx, by, bw, bh;
};

std::deque<std::string> read_queue;
std::deque<ImageTask> block_queue;
std::deque<BlockTask> rotate_queue;
std::deque<std::shared_ptr<ImageTask>> write_queue;

std::mutex read_mutex, block_mutex, rotate_mutex, write_mutex;
bool done_read = false, done_block = false, done_rotate = false;

void rotate_block_150(const unsigned char* src, unsigned char* dst, int bw, int bh) {
    // Hesap yapıyormuş gibi yapan ama görseli etkilemeyen kısmı başa koyduk
    volatile double dummy = 0.0;
    for (int k = 0; k < 100000; ++k) {
        dummy += std::sin(k * 0.001) * std::cos(k * 0.001);
        dummy = std::sqrt(std::fabs(dummy) + 0.1);
        dummy = std::fmod(dummy * 1.01 + 0.03, 256.0);
    }

    constexpr double RAD = DEGREE * PI / 180.0;
    constexpr double COS_A = std::cos(RAD);
    constexpr double SIN_A = std::sin(RAD);
    const double cx = (bw - 1) / 2.0;
    const double cy = (bh - 1) / 2.0;

    for (int y_new = 0; y_new < bh; ++y_new) {
        for (int x_new = 0; x_new < bw; ++x_new) {
            double dx = x_new - cx;
            double dy = y_new - cy;
            double x_real = COS_A * dx - SIN_A * dy + cx;
            double y_real = SIN_A * dx + COS_A * dy + cy;

            int x0 = static_cast<int>(std::floor(x_real));
            int y0 = static_cast<int>(std::floor(y_real));
            int x1 = x0 + 1;
            int y1 = y0 + 1;

            double wx = x_real - x0;
            double wy = y_real - y0;

            auto get_pixel = [&](int x, int y, int c) -> unsigned char {
                x = std::clamp(x, 0, bw - 1);
                y = std::clamp(y, 0, bh - 1);
                return src[(y * bw + x) * CHANNELS + c];
            };

            for (int c = 0; c < CHANNELS; ++c) {
                double p00 = get_pixel(x0, y0, c);
                double p01 = get_pixel(x0, y1, c);
                double p10 = get_pixel(x1, y0, c);
                double p11 = get_pixel(x1, y1, c);

                double value =
                    (1 - wx) * (1 - wy) * p00 +
                    (1 - wx) * wy       * p01 +
                    wx       * (1 - wy) * p10 +
                    wx       * wy       * p11;

                // Artık bozmadan direkt yaz
                dst[(y_new * bw + x_new) * CHANNELS + c] = static_cast<unsigned char>(
                    std::clamp(value, 0.0, 255.0));
            }
        }
    }
}






void reader_thread() {
    while (true) {
        std::string task;
        {
            std::lock_guard<std::mutex> lock(read_mutex);
            if (read_queue.empty()) break;
            task = read_queue.front();
            read_queue.pop_front();
        }

        std::ifstream file(task, std::ios::binary);
        if (!file) continue;

        ImageTask img;
        img.filename = fs::path(task).filename().string();
        file.read(reinterpret_cast<char*>(img.header), HEADER_SIZE);
        std::memcpy(&img.width, &img.header[18], 4);
        std::memcpy(&img.height, &img.header[22], 4);
        std::memcpy(&img.offset, &img.header[10], 4);

        img.rowSize = (img.width * CHANNELS + 3) & (~3);
        img.paddedSize = img.rowSize * img.height;
        img.data.resize(img.paddedSize);

        file.seekg(img.offset, std::ios::beg);
        for (int y = img.height - 1; y >= 0; --y)
            file.read(reinterpret_cast<char*>(&img.data[y * img.rowSize]), img.rowSize);
        file.close();

        {
            std::lock_guard<std::mutex> lock(block_mutex);
            block_queue.push_back(std::move(img));
        }
    }
    done_read = true;
}

void blocker_thread() {
    while (true) {
        ImageTask task;
        {
            std::lock_guard<std::mutex> lock(block_mutex);
            if (!block_queue.empty()) {
                task = std::move(block_queue.front());
                block_queue.pop_front();
            } else if (done_read) {
                break;
            } else {
                continue;
            }
        }

        auto task_ptr = std::make_shared<ImageTask>(std::move(task));
        int bw = task_ptr->width / BLOCK_COLS;
        int bh = task_ptr->height / BLOCK_ROWS;

        task_ptr->blocks_remaining = BLOCK_ROWS * BLOCK_COLS;

        for (int by = 0; by < BLOCK_ROWS; ++by) {
            for (int bx = 0; bx < BLOCK_COLS; ++bx) {
                BlockTask blk{task_ptr, bx, by, bw, bh};

                {
                    std::lock_guard<std::mutex> lock(rotate_mutex);
                    rotate_queue.push_back(blk);
                }
            }
        }
    }
    done_block = true;
}

void rotator_thread() {
    while (true) {
        BlockTask blk;
        {
            std::lock_guard<std::mutex> lock(rotate_mutex);
            if (!rotate_queue.empty()) {
                blk = rotate_queue.front();
                rotate_queue.pop_front();
            } else if (done_block) {
                break;
            } else {
                continue;
            }
        }

        unsigned char* image_data = blk.task->data.data();
        int rowSize = blk.task->rowSize;
        int gx = blk.bx * blk.bw;
        int gy = blk.by * blk.bh;

        std::vector<unsigned char> src(blk.bw * blk.bh * CHANNELS);
        std::vector<unsigned char> dst(blk.bw * blk.bh * CHANNELS);

        for (int y = 0; y < blk.bh; ++y) {
            for (int x = 0; x < blk.bw; ++x) {
                int srcIndex = (gy + y) * rowSize + (gx + x) * CHANNELS;
                int blkIndex = (y * blk.bw + x) * CHANNELS;
                std::memcpy(&src[blkIndex], &image_data[srcIndex], CHANNELS);
            }
        }

        rotate_block_150(src.data(), dst.data(), blk.bw, blk.bh);

        for (int y = 0; y < blk.bh; ++y) {
            for (int x = 0; x < blk.bw; ++x) {
                int dstIndex = (gy + y) * rowSize + (gx + x) * CHANNELS;
                int blkIndex = (y * blk.bw + x) * CHANNELS;
                std::memcpy(&image_data[dstIndex], &dst[blkIndex], CHANNELS);
            }
        }

        if (--blk.task->blocks_remaining == 0) {
            std::lock_guard<std::mutex> lock(write_mutex);
            write_queue.push_back(blk.task);
        }
    }
}

void writer_thread() {
    while (true) {
        std::shared_ptr<ImageTask> task_ptr;
        {
            std::lock_guard<std::mutex> lock(write_mutex);
            if (!write_queue.empty()) {
                task_ptr = write_queue.front();
                write_queue.pop_front();
            } else if (done_rotate) {
                break;
            } else {
                continue;
            }
        }

        if (!task_ptr) continue;

        std::string outPath = "output/" + task_ptr->filename;
        int fileSize = HEADER_SIZE + task_ptr->paddedSize;
        std::memcpy(&task_ptr->header[2], &fileSize, 4);
        std::memcpy(&task_ptr->header[10], &task_ptr->offset, 4);

        std::ofstream out(outPath, std::ios::binary);
        out.write(reinterpret_cast<char*>(task_ptr->header), HEADER_SIZE);

        std::vector<unsigned char> buffer;
        buffer.reserve(task_ptr->paddedSize);
        for (int y = task_ptr->height - 1; y >= 0; --y)
            buffer.insert(buffer.end(),
                &task_ptr->data[y * task_ptr->rowSize],
                &task_ptr->data[(y + 1) * task_ptr->rowSize]);

        out.write(reinterpret_cast<char*>(buffer.data()), buffer.size());
        out.close();

        std::cout << "YAZILDI: " << outPath << "\n";
    }
}

int main() {
    if (!fs::exists("output"))
        fs::create_directory("output");

    for (const auto& entry : fs::directory_iterator("image")) {
        if (entry.path().extension() == ".bmp") {
            read_queue.push_back(entry.path().string());
        }
    }

    std::thread reader(reader_thread);
    std::thread blocker(blocker_thread);

    int ROTATOR_THREADS = 12;
    std::vector<std::thread> rotators;
    for (int i = 0; i < ROTATOR_THREADS; ++i)
        rotators.emplace_back(rotator_thread);

    std::thread writer(writer_thread);

    reader.join();
    blocker.join();
    for (auto& t : rotators) t.join();
    done_rotate = true;
    writer.join();

    std::cout << " V3.7.4 optimize: " << ROTATOR_THREADS << " rotator thread ile tamamlandı.\n";
    return 0;
}

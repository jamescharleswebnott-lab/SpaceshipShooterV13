# 1. الحد الأدنى لإصدار CMake واسم المشروع
cmake_minimum_required(VERSION 3.10)
project(MyFirstGame)

# 1. إجبار CMake على احترام المتغيرات التي تنتهي بـ _ROOT
cmake_policy(SET CMP0074 NEW)

# 2. اضبط C++ 17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 3. أخبر Cmake أننا نريد الربط الثابت
set(SFML_STATIC_LIBRARIES TRUE)

# 4. أخبر CMake أين يجد مجلد SFML الخاص بنا
#set(SFML_DIR "C:/Program Files (x86)/SFML/lib/cmake/SFML")
set(SFML_ROOT "C:/Program Files (x86)/SFML")

# 3. هذا هو الحل السحري: نضيف مسار SFML إلى CMAKE_PREFIX_PATH
# هذا يخبر CMake أن يبحث عن *كل* المكتبات (بما فيها Ogg و Vorbis) داخل هذا المجلد
list(APPEND CMAKE_PREFIX_PATH "${SFML_ROOT}")

# 5. [الإصلاح النهائي] ابحث عن الحزمة (بالمكونات الصحيحة 대문자)
find_package(SFML 3.0 COMPONENTS System Window Graphics Audio REQUIRED)

# 6. أنشئ الملف التنفيذي
add_executable(MyGame src/main.cpp)

# 7. [الإصلاح النهائي] اربط المكتبات (باستخدام الهدف ذي الحرف الكبير)
target_link_libraries(MyGame
    PRIVATE
        SFML::Graphics
        SFML::Audio
        SFML::Window
        SFML::System
)

# 8. لملفات ويندوز (لإخفاء نافذة الكونسول عند التشغيل)
if(WIN32)
    target_link_options(MyGame PRIVATE -mwindows)
    
    # عند الربط الثابت على ويندوز، يجب إضافة هذه المكتبات يدوياً
    target_link_libraries(MyGame PRIVATE winmm gdi32 opengl32 freetype)
endif()
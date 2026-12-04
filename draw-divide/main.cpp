#include <Geode/Geode.hpp>

using namespace geode::prelude;

#ifdef GEODE_IS_WINDOWS
// Upstream Windows path, untouched.
double get_refresh_rate() {
	static const double refresh_rate = [] {
		DEVMODEA device_mode;
		memset(&device_mode, 0, sizeof(device_mode));
		device_mode.dmSize = sizeof(device_mode);
		device_mode.dmDriverExtra = 0;

		if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &device_mode) == 0) {
			return 60.0;
		} else {
			// TODO: see if there is a way to get the exact frequency?
			// like 59.940hz
			auto freq = device_mode.dmDisplayFrequency;
			// interlaced screens actually display twice of the reported frequency
			if (device_mode.dmDisplayFlags & DM_INTERLACED) {
				freq *= 2;
			}
			return static_cast<double>(freq);
		}
	}();
	return refresh_rate;
}
#elif defined(GEODE_IS_ANDROID)
// Android: read the real display refresh rate with JNI
// (android.view.Display.getRefreshRate()). Every step is guarded:
// on any failure (thread not attached to the JVM, missing class or
// method, null object, JNI exception) we fall back to 60.0, which
// keeps the mod fully usable. The mod's own "Override Visual FPS"
// setting also lets the user set the rate by hand.
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#include <jni.h>

namespace {

double query_android_refresh_rate() {
	using namespace cocos2d;

	// 1. org.cocos2dx.lib.Cocos2dxActivity.getContext() -> Landroid/content/Context;
	JniMethodInfo contextInfo{};
	if (!JniHelper::getStaticMethodInfo(contextInfo, "org/cocos2dx/lib/Cocos2dxActivity", "getContext", "()Landroid/content/Context;")) {
		return 60.0;
	}
	jobject context = contextInfo.env->CallStaticObjectMethod(contextInfo.classID, contextInfo.methodID);
	contextInfo.env->DeleteLocalRef(contextInfo.classID);
	if (!context || contextInfo.env->ExceptionCheck()) {
		if (context) contextInfo.env->DeleteLocalRef(context);
		contextInfo.env->ExceptionClear();
		return 60.0;
	}

	// 2. android.content.Context.getSystemService("window") -> WindowManager
	JniMethodInfo serviceInfo{};
	if (!JniHelper::getMethodInfo(serviceInfo, "android/content/Context", "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;")) {
		contextInfo.env->DeleteLocalRef(context);
		return 60.0;
	}
	jstring windowService = serviceInfo.env->NewStringUTF("window");
	if (!windowService) {
		serviceInfo.env->DeleteLocalRef(serviceInfo.classID);
		serviceInfo.env->DeleteLocalRef(context);
		return 60.0;
	}
	jobject windowManager = serviceInfo.env->CallObjectMethod(context, serviceInfo.methodID, windowService);
	serviceInfo.env->DeleteLocalRef(windowService);
	serviceInfo.env->DeleteLocalRef(serviceInfo.classID);
	serviceInfo.env->DeleteLocalRef(context);
	if (!windowManager || serviceInfo.env->ExceptionCheck()) {
		if (windowManager) serviceInfo.env->DeleteLocalRef(windowManager);
		serviceInfo.env->ExceptionClear();
		return 60.0;
	}

	// 3. android.view.WindowManager.getDefaultDisplay() -> Display
	JniMethodInfo displayInfo{};
	if (!JniHelper::getMethodInfo(displayInfo, "android/view/WindowManager", "getDefaultDisplay", "()Landroid/view/Display;")) {
		serviceInfo.env->DeleteLocalRef(windowManager);
		return 60.0;
	}
	jobject display = displayInfo.env->CallObjectMethod(windowManager, displayInfo.methodID);
	displayInfo.env->DeleteLocalRef(displayInfo.classID);
	displayInfo.env->DeleteLocalRef(windowManager);
	if (!display || displayInfo.env->ExceptionCheck()) {
		if (display) displayInfo.env->DeleteLocalRef(display);
		displayInfo.env->ExceptionClear();
		return 60.0;
	}

	// 4. android.view.Display.getRefreshRate() -> float
	JniMethodInfo rateInfo{};
	if (!JniHelper::getMethodInfo(rateInfo, "android/view/Display", "getRefreshRate", "()F")) {
		displayInfo.env->DeleteLocalRef(display);
		return 60.0;
	}
	jfloat rate = rateInfo.env->CallFloatMethod(display, rateInfo.methodID);
	rateInfo.env->DeleteLocalRef(rateInfo.classID);
	rateInfo.env->DeleteLocalRef(display);
	if (rateInfo.env->ExceptionCheck()) {
		rateInfo.env->ExceptionClear();
		return 60.0;
	}
	if (rate <= 0.f) {
		return 60.0;
	}
	return static_cast<double>(rate);
}

} // namespace

double get_refresh_rate() {
	static const double refresh_rate = query_android_refresh_rate();
	return refresh_rate;
}
#else
// iOS (and any other platform): no native refresh-rate query in a
// plain .cpp (UIScreen needs Objective-C++), so default to 60.0.
// The mod's own "Override Visual FPS" setting lets the user set
// another rate by hand (e.g. 120 on ProMotion displays).
double get_refresh_rate() {
	return 60.0;
}
#endif

double g_delta_count = 0.0;
bool g_enabled = true;
bool g_force_target_fps = false;
int g_force_fps = 60;

// #define DEBUG_FPS

#ifdef DEBUG_FPS
int count_total = 0;
int count_render = 0;
double total_time = 0.0;
#endif

#include <Geode/modify/CCDirector.hpp>
class $modify(CCDirector) {
	void drawScene() {
		// disable for first 150 frames of game being open
		if (!g_enabled || this->getTotalFrames() < 150) {
			return CCDirector::drawScene();
		}

		const double target_fps = g_force_target_fps ? static_cast<double>(g_force_fps) : get_refresh_rate();

		const double target_delta = 1.0 / target_fps;

		g_delta_count += this->getActualDeltaTime();

#ifdef DEBUG_FPS
		++count_total;
		total_time += this->getActualDeltaTime();
#endif

		// run full scene draw (glClear, visit) each time the counter is full
		if (g_delta_count >= target_delta) {
			// keep left over
			g_delta_count -= target_delta;
#ifdef DEBUG_FPS
			++count_render;
#endif
			return CCDirector::drawScene();
		}

#ifdef DEBUG_FPS
		if (total_time >= 1.f) {
			total_time = 0.0;
			log::debug("{} fps, {} tps", count_render, count_total);
			count_render = 0;
			count_total = 0;
		}
#endif

		// otherwise, we only run updates

		// this line seems to create a speedhack
		// this->calculateDeltaTime_();

		if (!this->isPaused()) {
			this->CCDirector::getScheduler()->CCScheduler::update(this->CCDirector::getDeltaTime());
		}

		if (this->getNextScene()) {
			this->setNextScene();
		}
	}
};

$on_mod(Loaded) {
	listenForSettingChanges<bool>("enabled", [](bool value) {
		g_enabled = value;
	});
	listenForSettingChanges<bool>("override-visual-fps", [](bool value) {
		g_force_target_fps = value;
	});
	listenForSettingChanges<int>("visual-fps", [](int value) {
		g_force_fps = value;
	});
	g_enabled = Mod::get()->getSettingValue<bool>("enabled");
	g_force_target_fps = Mod::get()->getSettingValue<bool>("override-visual-fps");
	g_force_fps = Mod::get()->getSettingValue<int>("visual-fps");
}

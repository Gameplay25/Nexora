#include <jni.h>

#include "loader/file_reader.h"
#include "loader/format_detector.h"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <new>
#include <string>
#include <vector>

#include <unistd.h>

namespace {

class ScopedFd {
public:
    explicit ScopedFd(int fd) : fd_(fd) {}

    ~ScopedFd() {
        if (fd_ >= 0) {
            ::close(fd_);
        }
    }

    ScopedFd(const ScopedFd&) = delete;
    ScopedFd& operator=(const ScopedFd&) = delete;

private:
    int fd_;
};

jstring MakeJavaString(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

}

extern "C" JNIEXPORT jstring JNICALL
Java_com_nexora_experimental_MainActivity_nativeInspectFile(
    JNIEnv* env,
    jobject,
    jint descriptor
) {
    ScopedFd incoming_fd(descriptor);

    if (descriptor < 0) {
        return MakeJavaString(env, "Error: descriptor inválido.");
    }

    try {
        Nexora::Loader::FileReader reader;

        if (!reader.OpenFd(descriptor)) {
            return MakeJavaString(
                env,
                "Error: no se pudo abrir el descriptor. "
                "Se necesita un archivo regular con acceso aleatorio."
            );
        }

        constexpr std::size_t HeaderSize = 0x204;

        const std::size_t read_size = static_cast<std::size_t>(
            std::min<std::uint64_t>(reader.Size(), HeaderSize)
        );

        std::vector<std::uint8_t> header;

        if (!reader.Read(0, read_size, header)) {
            return MakeJavaString(
                env,
                "Error: no se pudo leer la cabecera."
            );
        }

        const auto format = Nexora::Loader::DetectFormat(header);

        std::string result = "NEXORA: inspección completada\n";
        result += "Formato detectado: ";
        result += Nexora::Loader::FormatName(format);
        result += "\nTamaño: ";
        result += std::to_string(reader.Size());
        result += " bytes\n";
        result += "Lectura: por rangos, sin cargar el archivo completo.\n";

        if (format == Nexora::Loader::FileFormat::Xci) {
            result += "Contenedor: Nintendo Switch XCI.\n";
        } else if (format == Nexora::Loader::FileFormat::Pfs0) {
            result += "Contenedor: PFS0 / posible NSP.\n";
        } else if (format == Nexora::Loader::FileFormat::Nca) {
            result += "Archivo: Nintendo Content Archive.\n";
        } else if (format == Nexora::Loader::FileFormat::Unknown) {
            result += "Aviso: formato no reconocido.";
        }

        return MakeJavaString(env, result);

    } catch (const std::bad_alloc&) {
        return MakeJavaString(
            env,
            "Error: memoria insuficiente durante la inspección."
        );
    } catch (const std::exception&) {
        return MakeJavaString(
            env,
            "Error: excepción interna durante la inspección."
        );
    } catch (...) {
        return MakeJavaString(
            env,
            "Error: fallo interno desconocido."
        );
    }
}

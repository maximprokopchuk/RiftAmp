// LLVM-MinGW uses template UUID emulation for __uuidof. JUCE queries two
// DXGI smart pointers through the Windows SDK's __uuidof extension.
#include <windows.h>
#include <dxgi.h>
namespace juce { template <class T> class ComSmartPtr; }
template<> const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGIDevice>>() { return IID_IDXGIDevice; }
template<> const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGISurface>>() { return IID_IDXGISurface; }
extern "C" const CLSID CLSID_SpVoice = {0x96749377,0x3391,0x11d2,{0x9e,0xe3,0x00,0xc0,0x4f,0x79,0x73,0x96}};

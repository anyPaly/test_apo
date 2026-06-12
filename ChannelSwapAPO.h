// ChannelSwapAPO.h
// 左右声道切换 APO 头文件

#pragma once

#include <windows.h>
#include <audioclient.h>
#include <APOBaseExtension.h>
#include <APOParams.h>

// APO GUID - 需要唯一的 CLSID
// {E5C4F8A1-3B2D-4C9E-8F7A-1D2E3F4A5B6C}
DEFINE_GUID(CLSID_ChannelSwapAPO, 
    0xE5C4F8A1, 0x3B2D, 0x4C9E, 0x8F, 0x7A, 0x1D, 0x2E, 0x3F, 0x4A, 0x5B, 0x6C);

// APO 类
class CChannelSwapAPO : public CApoBaseExtension
{
public:
    CChannelSwapAPO();
    virtual ~CChannelSwapAPO();

    // IUnknown 接口
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject);
    STDMETHODIMP_(ULONG) AddRef();
    STDMETHODIMP_(ULONG) Release();

    // IAudioProcessingObject 接口
    STDMETHODIMP Initialize(LPCWSTR _pwszID, IPropertyStore* _pProperties);
    STDMETHODIMP GetLatency(LONG* _pLatency);
    STDMETHODIMP LockForProcess(UINT32 _u32InputFormatCount, 
                                WAVEFORMATEX** _ppwfxInputFormats,
                                UINT32 _u32OutputFormatCount,
                                WAVEFORMATEX** _ppwfxOutputFormats);
    STDMETHODIMP UnlockForProcess();

    // IAudioProcessingObjectRT 接口 (实时处理)
    STDMETHODIMP Process(UINT32 _u32NumInputConnections,
                         APO_CONNECTION_BUFFER* _pInputConnections,
                         UINT32 _u32NumOutputConnections,
                         APO_CONNECTION_BUFFER* _pOutputConnections,
                         UINT64 _u64DevicePosition,
                         UINT64 _u64QPCPosition);

    // CApoBaseExtension 虚函数
    virtual HRESULT GetParamsSize(DWORD* cbParams);
    virtual HRESULT GetParams(LPVOID pParams, DWORD cbParams);
    virtual HRESULT SetParams(const LPVOID pParams, DWORD cbParams);

private:
    LONG m_lRefCount;
    bool m_bLocked;
    WAVEFORMATEXTENSIBLE m_wfxFormat;
};

// COM 工厂类
class CClassFactory : public IClassFactory
{
public:
    CClassFactory();
    virtual ~CClassFactory();

    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject);
    STDMETHODIMP_(ULONG) AddRef();
    STDMETHODIMP_(ULONG) Release();
    
    STDMETHODIMP CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject);
    STDMETHODIMP LockServer(BOOL fLock);

private:
    LONG m_lRefCount;
};

// DLL 导出函数
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv);
STDAPI DllCanUnloadNow(void);
STDAPI DllRegisterServer(void);
STDAPI DllUnregisterServer(void);

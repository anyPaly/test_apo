// ChannelSwapAPO.cpp
// 左右声道切换 APO 实现

#include "ChannelSwapAPO.h"
#include <mmreg.h>
#include <stdio.h>
#include <initguid.h>

// 定义 GUID，避免链接错误
DEFINE_GUID(IID_IAudioProcessingObject, 0x9AB280DE, 0x9A61, 0x4C83, 0x9E, 0x27, 0x5B, 0x67, 0x7D, 0x6A, 0xBE, 0x07);
DEFINE_GUID(IID_IAudioProcessingObjectRT, 0x5F5A0F5A, 0x1C62, 0x4FCC, 0x9E, 0xF9, 0xC3, 0xE3, 0xA9, 0xD3, 0x3E, 0x3D);
DEFINE_GUID(IID_IAudioProcessingObjectConfiguration, 0x7C18637F, 0x41E5, 0x4D93, 0x8C, 0x12, 0x35, 0x5B, 0x6A, 0x76, 0x3C, 0x25);

// 全局变量
LONG g_lDllRefCount = 0;

// ============================================================================
// CChannelSwapAPO 实现
// ============================================================================

CChannelSwapAPO::CChannelSwapAPO() 
    : m_lRefCount(1), m_bLocked(false)
{
    InterlockedIncrement(&g_lDllRefCount);
    ZeroMemory(&m_wfxFormat, sizeof(m_wfxFormat));
}

CChannelSwapAPO::~CChannelSwapAPO()
{
}

STDMETHODIMP CChannelSwapAPO::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
        return E_POINTER;

    *ppvObject = nullptr;

    if (riid == __uuidof(IUnknown))
        *ppvObject = static_cast<IUnknown*>(this);
    else if (riid == __uuidof(IAudioProcessingObject))
        *ppvObject = static_cast<IAudioProcessingObject*>(this);
    else if (riid == __uuidof(IAudioProcessingObjectRT))
        *ppvObject = static_cast<IAudioProcessingObjectRT*>(this);
    else if (riid == __uuidof(IAudioProcessingObjectConfiguration))
        *ppvObject = static_cast<IAudioProcessingObjectConfiguration*>(this);
    else
        return E_NOINTERFACE;

    reinterpret_cast<IUnknown*>(*ppvObject)->AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) CChannelSwapAPO::AddRef()
{
    return InterlockedIncrement(&m_lRefCount);
}

STDMETHODIMP_(ULONG) CChannelSwapAPO::Release()
{
    LONG lRef = InterlockedDecrement(&m_lRefCount);
    
    if (lRef == 0)
    {
        delete this;
        return 0;
    }
    
    return lRef;
}

STDMETHODIMP CChannelSwapAPO::Initialize(LPCWSTR _pwszID, IPropertyStore* _pProperties)
{
    // 初始化 APO，这里可以读取属性配置
    return S_OK;
}

STDMETHODIMP CChannelSwapAPO::GetLatency(LONG* _pLatency)
{
    if (_pLatency == nullptr)
        return E_POINTER;
    
    // 返回 0 延迟，表示实时处理
    *_pLatency = 0;
    return S_OK;
}

STDMETHODIMP CChannelSwapAPO::LockForProcess(UINT32 _u32InputFormatCount,
                                              WAVEFORMATEX** _ppwfxInputFormats,
                                              UINT32 _u32OutputFormatCount,
                                              WAVEFORMATEX** _ppwfxOutputFormats)
{
    if (_u32InputFormatCount == 0 || _u32OutputFormatCount == 0 ||
        _ppwfxInputFormats == nullptr || _ppwfxOutputFormats == nullptr ||
        _ppwfxInputFormats[0] == nullptr || _ppwfxOutputFormats[0] == nullptr)
    {
        return E_INVALIDARG;
    }

    WAVEFORMATEX* pInFmt = _ppwfxInputFormats[0];
    WAVEFORMATEX* pOutFmt = _ppwfxOutputFormats[0];

    // 验证格式：必须是 PCM 或 IEEE Float，立体声
    if (pInFmt->wFormatTag != WAVE_FORMAT_PCM && 
        pInFmt->wFormatTag != WAVE_FORMAT_IEEE_FLOAT &&
        !(pInFmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE && 
          reinterpret_cast<WAVEFORMATEXTENSIBLE*>(pInFmt)->SubFormat == MEDIASUBTYPE_PCM ||
          reinterpret_cast<WAVEFORMATEXTENSIBLE*>(pInFmt)->SubFormat == MEDIASUBTYPE_IEEE_FLOAT))
    {
        return E_INVALIDARG;
    }

    if (pInFmt->nChannels != 2 || pOutFmt->nChannels != 2)
    {
        return E_INVALIDARG;
    }

    // 验证输入输出格式匹配
    if (pInFmt->nSamplesPerSec != pOutFmt->nSamplesPerSec ||
        pInFmt->wBitsPerSample != pOutFmt->wBitsPerSample ||
        pInFmt->nBlockAlign != pOutFmt->nBlockAlign)
    {
        return E_INVALIDARG;
    }

    // 保存格式信息
    if (pInFmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
    {
        m_wfxFormat = *reinterpret_cast<WAVEFORMATEXTENSIBLE*>(pInFmt);
    }
    else
    {
        m_wfxFormat.Format = *pInFmt;
        m_wfxFormat.SubFormat = (pInFmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) ? 
                                MEDIASUBTYPE_IEEE_FLOAT : MEDIASUBTYPE_PCM;
    }

    m_bLocked = true;
    return S_OK;
}

STDMETHODIMP CChannelSwapAPO::UnlockForProcess()
{
    m_bLocked = false;
    ZeroMemory(&m_wfxFormat, sizeof(m_wfxFormat));
    return S_OK;
}

STDMETHODIMP CChannelSwapAPO::Process(UINT32 _u32NumInputConnections,
                                       APO_CONNECTION_BUFFER* _pInputConnections,
                                       UINT32 _u32NumOutputConnections,
                                       APO_CONNECTION_BUFFER* _pOutputConnections,
                                       UINT64 _u64DevicePosition,
                                       UINT64 _u64QPCPosition)
{
    if (!m_bLocked || _u32NumInputConnections == 0 || _u32NumOutputConnections == 0 ||
        _pInputConnections == nullptr || _pOutputConnections == nullptr)
    {
        return E_INVALIDARG;
    }

    APO_CONNECTION_BUFFER* pInput = &_pInputConnections[0];
    APO_CONNECTION_BUFFER* pOutput = &_pOutputConnections[0];

    if (pInput->pBuffer == nullptr || pOutput->pBuffer == nullptr ||
        pInput->u32ValidFrameCount == 0)
    {
        return E_INVALIDARG;
    }

    BYTE* pInData = reinterpret_cast<BYTE*>(pInput->pBuffer);
    BYTE* pOutData = reinterpret_cast<BYTE*>(pOutput->pBuffer);
    UINT32 u32Frames = pInput->u32ValidFrameCount;
    UINT32 u32Channels = m_wfxFormat.Format.nChannels;
    UINT32 u32BitsPerSample = m_wfxFormat.Format.wBitsPerSample;
    UINT32 u32BytesPerSample = u32BitsPerSample / 8;

    // 交换左右声道
    for (UINT32 i = 0; i < u32Frames; i++)
    {
        BYTE* pLeft = pInData + (i * u32Channels * u32BytesPerSample);
        BYTE* pRight = pLeft + u32BytesPerSample;
        
        BYTE* pOutLeft = pOutData + (i * u32Channels * u32BytesPerSample);
        BYTE* pOutRight = pOutLeft + u32BytesPerSample;

        // 交换左右声道数据
        memcpy(pOutLeft, pRight, u32BytesPerSample);
        memcpy(pOutRight, pLeft, u32BytesPerSample);
    }

    pOutput->u32ValidFrameCount = pInput->u32ValidFrameCount;
    return S_OK;
}

// ============================================================================
// CClassFactory 实现
// ============================================================================

CClassFactory::CClassFactory() : m_lRefCount(1)
{
    InterlockedIncrement(&g_lDllRefCount);
}

CClassFactory::~CClassFactory()
{
}

STDMETHODIMP CClassFactory::QueryInterface(REFIID riid, void** ppvObject)
{
    if (ppvObject == nullptr)
        return E_POINTER;

    *ppvObject = nullptr;

    if (riid == __uuidof(IUnknown) || riid == __uuidof(IClassFactory))
        *ppvObject = static_cast<IClassFactory*>(this);
    else
        return E_NOINTERFACE;

    reinterpret_cast<IUnknown*>(*ppvObject)->AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) CClassFactory::AddRef()
{
    return InterlockedIncrement(&m_lRefCount);
}

STDMETHODIMP_(ULONG) CClassFactory::Release()
{
    LONG lRef = InterlockedDecrement(&m_lRefCount);
    
    if (lRef == 0)
    {
        delete this;
        return 0;
    }
    
    return lRef;
}

STDMETHODIMP CClassFactory::CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject)
{
    if (pUnkOuter != nullptr)
        return CLASS_E_NOAGGREGATION;

    if (ppvObject == nullptr)
        return E_POINTER;

    *ppvObject = nullptr;

    CChannelSwapAPO* pAPO = new CChannelSwapAPO();
    if (pAPO == nullptr)
        return E_OUTOFMEMORY;

    HRESULT hr = pAPO->QueryInterface(riid, ppvObject);
    pAPO->Release();

    return hr;
}

STDMETHODIMP CClassFactory::LockServer(BOOL fLock)
{
    if (fLock)
        InterlockedIncrement(&g_lDllRefCount);
    else
        InterlockedDecrement(&g_lDllRefCount);
    
    return S_OK;
}

// ============================================================================
// DLL 导出函数
// ============================================================================

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv)
{
    if (ppv == nullptr)
        return E_POINTER;

    *ppv = nullptr;

    if (rclsid != CLSID_ChannelSwapAPO)
        return CLASS_E_CLASSNOTAVAILABLE;

    CClassFactory* pFactory = new CClassFactory();
    if (pFactory == nullptr)
        return E_OUTOFMEMORY;

    HRESULT hr = pFactory->QueryInterface(riid, ppv);
    pFactory->Release();

    return hr;
}

STDAPI DllCanUnloadNow(void)
{
    return (g_lDllRefCount == 0) ? S_OK : S_FALSE;
}

// ============================================================================
// 注册表操作
// ============================================================================

static const wchar_t* szApoName = L"Channel Swap APO";
static const wchar_t* szApoPath = L"ChannelSwapAPO.dll";

STDAPI DllRegisterServer(void)
{
    HKEY hKey = nullptr;
    WCHAR szCLSID[64];
    WCHAR szKeyPath[256];
    HRESULT hr = S_OK;

    // 转换 CLSID 为字符串
    StringFromGUID2(CLSID_ChannelSwapAPO, szCLSID, ARRAYSIZE(szCLSID));

    // 创建 HKCR\CLSID\{...} 键
    swprintf_s(szKeyPath, ARRAYSIZE(szKeyPath), L"CLSID\\%s", szCLSID);
    if (RegCreateKeyExW(HKEY_CLASSES_ROOT, szKeyPath, 0, nullptr, 0, 
                        KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
    {
        return SELFREG_E_CLASS;
    }

    // 设置默认值为 APO 名称
    RegSetValueExW(hKey, nullptr, 0, REG_SZ, 
                   reinterpret_cast<const BYTE*>(szApoName), 
                   (wcslen(szApoName) + 1) * sizeof(WCHAR));
    RegCloseKey(hKey);

    // 创建 InProcServer32 子键
    swprintf_s(szKeyPath, ARRAYSIZE(szKeyPath), L"CLSID\\%s\\InProcServer32", szCLSID);
    if (RegCreateKeyExW(HKEY_CLASSES_ROOT, szKeyPath, 0, nullptr, 0,
                        KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
    {
        return SELFREG_E_CLASS;
    }

    // 获取当前 DLL 路径
    WCHAR szDllPath[MAX_PATH];
    GetModuleFileNameW(nullptr, szDllPath, MAX_PATH);

    // 设置 DLL 路径
    RegSetValueExW(hKey, nullptr, 0, REG_SZ,
                   reinterpret_cast<const BYTE*>(szDllPath),
                   (wcslen(szDllPath) + 1) * sizeof(WCHAR));

    // 设置 ThreadingModel
    const wchar_t* szThreadingModel = L"Both";
    RegSetValueExW(hKey, L"ThreadingModel", 0, REG_SZ,
                   reinterpret_cast<const BYTE*>(szThreadingModel),
                   (wcslen(szThreadingModel) + 1) * sizeof(WCHAR));
    RegCloseKey(hKey);

    // 注册 APO 到 Software\Microsoft\Windows\CurrentVersion\MMDevices\AudioEffects
    // 这里简化处理，实际可能需要更复杂的注册逻辑

    return hr;
}

STDAPI DllUnregisterServer(void)
{
    WCHAR szCLSID[64];
    WCHAR szKeyPath[256];

    // 转换 CLSID 为字符串
    StringFromGUID2(CLSID_ChannelSwapAPO, szCLSID, ARRAYSIZE(szCLSID));

    // 删除注册表项
    swprintf_s(szKeyPath, ARRAYSIZE(szKeyPath), L"CLSID\\%s\\InProcServer32", szCLSID);
    RegDeleteKeyW(HKEY_CLASSES_ROOT, szKeyPath);

    swprintf_s(szKeyPath, ARRAYSIZE(szKeyPath), L"CLSID\\%s", szCLSID);
    RegDeleteKeyW(HKEY_CLASSES_ROOT, szKeyPath);

    return S_OK;
}

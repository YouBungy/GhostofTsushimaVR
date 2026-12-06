// Discovery tests inspect this DLL on disk. It is never loaded.
#define PROVIDER_EXPORT(name) extern "C" __declspec(dllexport) void name() {}
PROVIDER_EXPORT(xrNegotiateLoaderApiLayerInterface)
PROVIDER_EXPORT(OFXR_GetProviderApiVersionV2)
PROVIDER_EXPORT(OFXR_GetControlSnapshotV2)
PROVIDER_EXPORT(OFXR_RequestControlV2)
PROVIDER_EXPORT(OFXR_PublishDlssGuidesV2)
PROVIDER_EXPORT(OFXR_RetireDlssGuideStreamV2)
PROVIDER_EXPORT(OFXR_ConfigureDlssGuidesV2)

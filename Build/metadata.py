import plistlib,sys
fmt=sys.argv[1]
au=fmt=='component'
info=dict(CFBundleName='RIFT',CFBundleDisplayName='RIFT',CFBundlePackageType='BNDL',CFBundleSignature='????',
          CFBundleExecutable='RIFT',CFBundleIdentifier='audio.rift.RIFT.'+fmt,CFBundleDevelopmentRegion='en',
          CFBundleInfoDictionaryVersion='6.0',CFBundleShortVersionString='0.22.1',CFBundleVersion='0.22.1',
          LSMinimumSystemVersion='11.0',NSHighResolutionCapable=True,NSHumanReadableCopyright='RIFT Audio')
if fmt=='app':
    info.update(CFBundlePackageType='APPL',CFBundleIconFile='RIFT.icns',CFBundleIdentifier='audio.rift.RIFT.desktop',
                NSMicrophoneUsageDescription='RIFT uses your selected audio input for real-time guitar monitoring.',
                NSPrincipalClass='NSApplication',LSApplicationCategoryType='public.app-category.music')
if au:
    info['AudioComponents']=[dict(name='Rift Audio: RIFT',description='Guitar amplifier and stereo effects',type='aufx',
        subtype='Rft1',manufacturer='RftA',factoryFunction='RIFTAUFactory',version=0x1601,sandboxSafe=True,
        tags=['Effects'])]
with open(sys.argv[2],'wb') as f: plistlib.dump(info,f)

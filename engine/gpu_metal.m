// gpu_metal.m: gpu.h by means of Metal. Needs ARC (-fobjc-arc). It can be built and started on any
// macOS, but before macOS 15 gpu_open() fails.
#include "gpu.h"
#include <CommonCrypto/CommonDigest.h>
#import <Metal/Metal.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>

struct GpuImage {
  id<MTLTexture> texture;
};
struct GpuKernel {
  id<MTLComputePipelineState> state;
  MTLSize group;
};
struct GpuPainter {
  id<MTLRenderPipelineState> state;
  id<MTLDepthStencilState> depth;
};
struct GpuBatch {
  id<MTLCommandBuffer> commands;
  id<MTLComputeCommandEncoder> kernels; // one of these two is open, or none
  id<MTLRenderCommandEncoder> painting;
};

static id<MTLDevice> device;
static id<MTLCommandQueue> queue;
static char *error;

const char *gpu_error(void) { return error ? error : "no error"; }

static int passes;
int gpu_error_passes(void) { return passes; }

static void *complain(NSString *what) {
  free(error);
  error = strdup(what.UTF8String);
  return 0;
}

// ---- what macOS 15 brought ------------------------------------------------------
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 150000
API_AVAILABLE(macos(15.0)) static id<MTLResidencySet> reachable; // memory reached by its address

static int open_queue(void) {
  if (@available(macOS 15, *)) {
    NSError *why = nil;
    reachable = [device newResidencySetWithDescriptor:[MTLResidencySetDescriptor new] error:&why];
    queue = [device newCommandQueue];
    if (reachable && queue) {
      [queue addResidencySet:reachable];
      return 1;
    }
    complain(why ? why.localizedDescription : @"Metal gives no command queue");
    queue = nil;
  } else
    complain(@"to draw with the graphics chip needs macOS 15 or later");
  return 0;
}

static void reach(id<MTLBuffer> b, int on) {
  if (@available(macOS 15, *)) {
    if (on)
      [reachable addAllocation:b];
    else
      [reachable removeAllocation:b];
    [reachable commit];
  }
}

static void choose_language(MTLCompileOptions *o) {
  if (@available(macOS 15, *)) {
    o.languageVersion = MTLLanguageVersion3_2;
    o.mathMode = MTLMathModeFast;
  }
}
#else // Apple's headers are older: all else is built, but nothing gets past gpu_open()
static int open_queue(void) {
  complain(@"to draw with the graphics chip needs macOS 15 or later, and Apple's command line "
           @"tools for it; this program was built with older ones");
  return 0;
}
static void reach(id<MTLBuffer> b, int on) { (void)b, (void)on; }
static void choose_language(MTLCompileOptions *o) { (void)o; }
#endif

int gpu_open(void) {
  if (queue)
    return 1;
  device = MTLCreateSystemDefaultDevice();
  if (!device) {
    complain(@"this machine has no graphics chip that Metal can use");
    return 0;
  }
  if (![device supportsFamily:MTLGPUFamilyApple7]) {
    complain(@"the graphics chip must be an Apple M1 or later");
    return 0;
  }
  return open_queue();
}

// ---- memory and images ----------------------------------------------------------
GpuMemory gpu_memory(size_t size) {
  id<MTLBuffer> b = [device newBufferWithLength:size ? size : 4
                                        options:MTLResourceStorageModeShared];
  if (!b) {
    complain(@"out of memory");
    return (GpuMemory){0};
  }
  reach(b, 1);
  uint64_t address = 0;
  if (@available(macOS 13, *)) // always so after gpu_open()
    address = b.gpuAddress;
  return (GpuMemory){b.contents, address, size, (void *)CFBridgingRetain(b)};
}

void gpu_free(GpuMemory *m) {
  if (m->own) {
    id<MTLBuffer> b = CFBridgingRelease(m->own);
    reach(b, 0);
  }
  *m = (GpuMemory){0};
}

static MTLPixelFormat pixel_format(GpuFormat f) {
  switch (f) {
  case GPU_NONE:
    return MTLPixelFormatInvalid;
  case GPU_DEPTH:
    return MTLPixelFormatDepth32Float;
  case GPU_R32U:
    return MTLPixelFormatR32Uint;
  case GPU_R32F:
    return MTLPixelFormatR32Float;
  case GPU_RG32F:
    return MTLPixelFormatRG32Float;
  case GPU_RG16F:
    return MTLPixelFormatRG16Float;
  case GPU_RGBA16F:
    return MTLPixelFormatRGBA16Float;
  case GPU_RGBA32F:
    return MTLPixelFormatRGBA32Float;
  case GPU_RGBA8:
    return MTLPixelFormatRGBA8Unorm;
  }
}

GpuImage *gpu_image(GpuFormat format, int w, int h) {
  MTLTextureDescriptor *d =
      [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pixel_format(format)
                                                         width:w
                                                        height:h
                                                     mipmapped:NO];
  d.storageMode = MTLStorageModePrivate;
  d.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
  if (format != GPU_DEPTH)
    d.usage |= MTLTextureUsageShaderWrite;
  id<MTLTexture> t = [device newTextureWithDescriptor:d];
  GpuImage *image = calloc(1, sizeof *image);
  if (!t || !image) {
    free(image);
    return complain(@"out of memory for an image");
  }
  image->texture = t;
  return image;
}

// ---- programs -------------------------------------------------------------------
// What a static_assert says is written for people. The compiler puts its own words before it:
//   film.c: paint:12:1: error: static_assert failed due to requirement '...' "the words"
static NSString *said_by_assert(NSString *why) {
  NSRange failed = [why rangeOfString:@"static_assert failed"];
  if (failed.location == NSNotFound)
    return why;
  NSString *line = [why substringWithRange:[why lineRangeForRange:failed]];
  NSRange last = [line rangeOfString:@"\"" options:NSBackwardsSearch];
  NSRange first = [line rangeOfString:@"' \"" options:NSBackwardsSearch];
  if (first.location == NSNotFound || last.location < NSMaxRange(first))
    return why;
  NSUInteger from = NSMaxRange(first);
  return [line substringWithRange:NSMakeRange(from, last.location - from)];
}

static MTLCompileOptions *options_with(const GpuDefine *defines) {
  MTLCompileOptions *o = [MTLCompileOptions new];
  NSMutableDictionary *macros = [NSMutableDictionary new];
  for (; defines && defines->name; defines++)
    macros[@(defines->name)] = @(defines->value);
  o.preprocessorMacros = macros;
  choose_language(o);
  return o;
}

static id<MTLLibrary> compile(const char *text, MTLCompileOptions *o) {
  NSError *why = nil;
  id<MTLLibrary> l = [device newLibraryWithSource:@(text) options:o error:&why];
  if (!l)
    complain(said_by_assert(why.localizedDescription));
  return l;
}

static id<MTLFunction> function(id<MTLLibrary> code, const char *name) {
  id<MTLFunction> f = [code newFunctionWithName:@(name)];
  if (!f)
    complain([NSString stringWithFormat:@"there is no function %s for the chip", name]);
  return f;
}

static void set_blend(MTLRenderPipelineColorAttachmentDescriptor *c, GpuBlend blend) {
  c.blendingEnabled = blend != GPU_REPLACE;
  if (blend == GPU_OVER) {
    c.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
    c.sourceAlphaBlendFactor = MTLBlendFactorOne; // what is solid stays solid
    c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor =
        MTLBlendFactorOneMinusSourceAlpha;
  }
  if (blend == GPU_MIN || blend == GPU_MAX) {
    c.rgbBlendOperation = c.alphaBlendOperation =
        blend == GPU_MIN ? MTLBlendOperationMin : MTLBlendOperationMax;
    c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor = MTLBlendFactorOne;
  }
}

static id painter_wanted(id<MTLLibrary> code, const GpuPaint *p) {
  MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
  d.vertexFunction = function(code, p->vertex);
  d.fragmentFunction = function(code, p->fragment);
  if (!d.vertexFunction || !d.fragmentFunction)
    return nil;
  for (int i = 0; i < GPU_TARGETS; i++) {
    if (!p->target[i])
      continue;
    d.colorAttachments[i].pixelFormat = pixel_format(p->target[i]);
    set_blend(d.colorAttachments[i], p->blend);
  }
  if (p->depth)
    d.depthAttachmentPixelFormat = pixel_format(GPU_DEPTH);
  return d;
}

// Left to itself Metal gives each thread of a large kernel many registers, and so has room for
// fewer threads. More threads with fewer registers are quicker. 1024 is the most that is allowed.
enum { MOST_THREADS = 1024 };

static id kernel_wanted(id<MTLLibrary> code, const char *name) {
  MTLComputePipelineDescriptor *d = [MTLComputePipelineDescriptor new];
  d.computeFunction = function(code, name);
  d.maxTotalThreadsPerThreadgroup = MOST_THREADS;
  return d.computeFunction ? d : nil;
}

// Metal may refuse to make a kernel with that many threads. Then the number is left to Metal, for
// all that is made of this descriptor from then on. Gives 1 if it is worth another try.
static int ask_less(id wanted, const GpuProgram *p) {
  if (!p->kernel || ![wanted maxTotalThreadsPerThreadgroup])
    return 0;
  [wanted setMaxTotalThreadsPerThreadgroup:0];
  return 1;
}

static NSArray *all_wanted(id<MTLLibrary> code, const GpuProgram *list, int n) {
  NSMutableArray *all = [NSMutableArray new];
  for (int i = 0; i < n; i++) {
    id d = list[i].kernel ? kernel_wanted(code, list[i].name)
                          : painter_wanted(code, &list[i].paint);
    if (!d)
      return nil;
    [all addObject:d];
  }
  return all;
}

// Makes them one after the other, out of the archive if they are in it. only_kept: it is an error
// if one is not, and nothing is compiled.
static NSArray *states(NSArray *wanted, const GpuProgram *list, id<MTLBinaryArchive> archive,
                       int only_kept) {
  NSMutableArray *all = [NSMutableArray new];
  MTLPipelineOption how =
      only_kept ? MTLPipelineOptionFailOnBinaryArchiveMiss : MTLPipelineOptionNone;
  for (id d in wanted) {
    const GpuProgram *p = &list[all.count];
    NSError *why = nil;
    if (archive)
      [d setBinaryArchives:@[ archive ]];
    id s;
    do
      s = p->kernel ? (id)[device newComputePipelineStateWithDescriptor:d
                                                                options:how
                                                             reflection:nil
                                                                  error:&why]
                    : (id)[device newRenderPipelineStateWithDescriptor:d
                                                               options:how
                                                            reflection:nil
                                                                 error:&why];
    while (!s && ask_less(d, p));
    if (!s) {
      complain([NSString stringWithFormat:@"%s: %@", p->kernel ? p->name : p->paint.fragment,
                                          why.localizedDescription]);
      return nil;
    }
    [all addObject:s];
  }
  return all;
}

// Compiles them all. *whole: none is missing. If one is, states() meets the same fault and tells
// it.
static id<MTLBinaryArchive> compiled(NSArray *wanted, const GpuProgram *list, int *whole) {
  id<MTLBinaryArchive> archive =
      [device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:nil];
  *whole = archive != nil;
  for (NSUInteger i = 0; archive && i < wanted.count; i++) {
    int added;
    do
      added = list[i].kernel
                  ? [archive addComputePipelineFunctionsWithDescriptor:wanted[i] error:nil]
                  : [archive addRenderPipelineFunctionsWithDescriptor:wanted[i] error:nil];
    while (!added && ask_less(wanted[i], &list[i]));
    *whole &= added;
  }
  return archive;
}

// ---- a folder for caches that nobody else has -----------------------------------
// Metal puts an archive together in com.apple.gpuarchiver/gpuarchiver-XXXXXX, in the user's folder
// for caches. It never removes that and does not say which one it is. But it asks macOS where the
// caches are, once, and macOS puts what this variable says behind the path. So a program that makes
// an archive gets a folder of its own, and that goes when the program ends. If anything of this
// fails, or macOS takes no notice of the variable one day, it goes on without.
#define BEHIND_CACHES "DIRHELPER_USER_DIR_SUFFIX" // Apple's Libc, dirhelper_priv.h

static NSString *own_caches, *behind; // behind: what the variable said before

static NSString *own_name(int pid, unsigned long long time) { // no two programs have the same
  return [NSString stringWithFormat:@"onda-chip-%d-%llx", pid, time];
}

static NSString *caches(void) {
  char path[PATH_MAX];
  size_t size = confstr(_CS_DARWIN_USER_CACHE_DIR, path, sizeof path);
  if (size < 2 || size > sizeof path)
    return nil;
  path[size - 2] = 0; // it ends with a /
  return @(path);
}

static int real_folder(NSString *path) { // of this user, and no link to one
  struct stat s;
  return !lstat(path.fileSystemRepresentation, &s) && S_ISDIR(s.st_mode) && s.st_uid == getuid();
}

// What killed programs left: the number in the name is no process's any more. It is put into this
// program's folder and goes with it. If two do that at the same time, only one of them gets it.
static void take_left_caches(void) {
  NSString *all = own_caches.stringByDeletingLastPathComponent;
  for (NSString *name in [NSFileManager.defaultManager contentsOfDirectoryAtPath:all error:nil]) {
    int pid = 0;
    unsigned long long time = 0;
    NSString *left = [all stringByAppendingPathComponent:name];
    if (sscanf(name.UTF8String, "onda-chip-%d-%llx", &pid, &time) == 2 && pid > 0 &&
        [name isEqual:own_name(pid, time)] && real_folder(left) && kill(pid, 0) && errno == ESRCH)
      rename(left.fileSystemRepresentation,
             [own_caches stringByAppendingPathComponent:name].fileSystemRepresentation);
  }
}

static int remove_one(const char *path, const struct stat *s, int kind, struct FTW *where) {
  remove(path);
  return 0;
}

static void remove_own_caches(void) {
  @autoreleasepool {
    if (!real_folder(own_caches))
      return;
    take_left_caches();
    // FTW_PHYS: of a link in it only the link goes
    nftw(own_caches.fileSystemRepresentation, remove_one, 8, FTW_DEPTH | FTW_PHYS);
  }
}

static void leave_own_caches(void) {
  if (behind)
    setenv(BEHIND_CACHES, behind.UTF8String, 1);
  else
    unsetenv(BEHIND_CACHES);
}

// From before the first compile until the archive is written: if Metal's store knows all, only the
// writing asks. The folder of temporary files follows the variable, too, and what macOS makes there
// nobody can remove. So nothing here may ask for that one meanwhile.
static void take_own_caches(void) {
  NSString *store = [caches() stringByAppendingPathComponent:@"com.apple.metal"];
  NSString *name = own_caches.lastPathComponent
                       ?: own_name(getpid(), clock_gettime_nsec_np(CLOCK_REALTIME));
  const char *before = getenv(BEHIND_CACHES);
  behind = before ? @(before) : nil;
  setenv(BEHIND_CACHES, name.UTF8String, 1);
  if (own_caches) // it is there since an earlier archive
    return;
  NSString *own = caches();
  if (!store || ![own.lastPathComponent isEqual:name] || !real_folder(own)) {
    leave_own_caches();
    return;
  }
  // What Metal itself keeps of all that was ever compiled stays where it is, for all programs.
  NSString *link = [own stringByAppendingPathComponent:store.lastPathComponent];
  mkdir(store.fileSystemRepresentation, 0755);
  if (symlink(store.fileSystemRepresentation, link.fileSystemRepresentation)) {
    rmdir(own.fileSystemRepresentation); // Metal crashes where it cannot write
    leave_own_caches();
    return;
  }
  own_caches = own;
  atexit(remove_own_caches);
}

// ---- the file of what was compiled ----------------------------------------------
// It is Metal's own archive, which holds the compiled text as well as the programs of this chip.
// Metal does not mind what follows it: the key, and the sum of all before the sum. Metal does not
// see every damage itself.
enum { SUM = CC_SHA256_DIGEST_LENGTH };

static NSData *sum_of(const void *from, size_t size) {
  uint8_t sum[SUM];
  CC_SHA256(from, (CC_LONG)size, sum);
  return [NSData dataWithBytes:sum length:SUM];
}

// Every option by its name and value, as Metal lists them. The first line is an address. The two
// that matter most come first, should another macOS list less.
static NSString *all_options(MTLCompileOptions *o) {
  NSArray *lines = [o.description componentsSeparatedByString:@"\n"];
  NSArray *listed = [lines subarrayWithRange:NSMakeRange(1, lines.count - 1)];
  return [NSString stringWithFormat:@"%lu %@\n%@\n%@", (unsigned long)o.languageVersion,
                                    [o valueForKey:@"mathMode"], o.preprocessorMacros,
                                    [listed componentsJoinedByString:@"\n"]];
}

static NSData *key_of(const char *text, MTLCompileOptions *o) {
  char system[64] = "";
  size_t size = sizeof system - 1;
  sysctlbyname("kern.osversion", system, &size, 0, 0); // the build, such as 24A335
  NSString *all = [NSString
      stringWithFormat:@"1 %s %@\n%@\n%@", system, device.name, all_options(o), @(text)];
  NSData *bytes = [all dataUsingEncoding:NSUTF8StringEncoding];
  return sum_of(bytes.bytes, bytes.length);
}

// The bytes of a file that is whole and has that key, or nil. The key is looked at first.
static NSData *kept(NSString *file, NSData *key) {
  NSFileHandle *f = [NSFileHandle fileHandleForReadingAtPath:file];
  unsigned long long size = 0;
  if (![f seekToEndReturningOffset:&size error:nil] || size <= 2 * SUM ||
      ![f seekToOffset:size - 2 * SUM error:nil] ||
      ![[f readDataUpToLength:SUM error:nil] isEqual:key] || ![f seekToOffset:0 error:nil])
    return nil;
  NSData *all = [f readDataToEndOfFileAndReturnError:nil];
  if (all.length != size)
    return nil;
  NSData *sum = [all subdataWithRange:NSMakeRange(size - SUM, SUM)];
  return [sum isEqual:sum_of(all.bytes, size - SUM)] ? all : nil;
}

// These signals wait the fraction of a second that writing takes, or half files would be left.
static void delay_stops(int on) {
  static sigset_t before;
  sigset_t stops;
  sigemptyset(&stops);
  sigaddset(&stops, SIGHUP), sigaddset(&stops, SIGINT), sigaddset(&stops, SIGTERM);
  if (on)
    pthread_sigmask(SIG_BLOCK, &stops, &before);
  else
    pthread_sigmask(SIG_SETMASK, &before, 0);
}

static NSData *archive_bytes(id<MTLBinaryArchive> archive) { // Metal only gives it to a file
  NSString *name = [NSString stringWithFormat:@"onda-%d.chip", getpid()];
  NSString *folder = own_caches ?: NSTemporaryDirectory();
  NSString *file = [folder stringByAppendingPathComponent:name];
  NSError *why = nil;
  NSData *all = nil;
  delay_stops(1);
  if ([archive serializeToURL:[NSURL fileURLWithPath:file] error:&why])
    all = [NSData dataWithContentsOfFile:file options:0 error:&why];
  unlink(file.fileSystemRepresentation);
  delay_stops(0);
  if (!all)
    complain(why.localizedDescription);
  return all;
}

// Opens a file and holds it, so that only one program writes it. -1: it cannot, or another does.
static int hold(const char *name) {
  for (;;) {
    struct stat ours, there;
    int fd = open(name, O_WRONLY | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB)) {
      int why = errno;
      close(fd);
      errno = why;
      return -1;
    }
    if (!fstat(fd, &ours) && !stat(name, &there) && ours.st_ino == there.st_ino)
      return fd;
    close(fd); // whoever held it before has given it its final name
  }
}

static int write_all(int fd, NSData *bytes) {
  const char *at = bytes.bytes;
  for (size_t left = bytes.length; left;) {
    ssize_t n = write(fd, at, left);
    if (n <= 0)
      return 0;
    at += n;
    left -= n;
  }
  return 1;
}

// Writes under another name first, so that nobody ever finds half a file. That name is always the
// same: what a killed program left there is written over.
static int replace(const char *file, NSData *bytes) {
  const char *part = [@(file) stringByAppendingString:@".part"].fileSystemRepresentation;
  delay_stops(1);
  int fd = hold(part);
  int busy = fd < 0 && errno == EWOULDBLOCK; // another start of this program is writing the same
  int good = busy ||
             (fd >= 0 && !ftruncate(fd, 0) && write_all(fd, bytes) && !rename(part, file));
  if (!good)
    complain([NSString stringWithFormat:@"cannot write %@: %s", @(file), strerror(errno)]);
  if (fd >= 0 && !good)
    unlink(part);
  close(fd);
  delay_stops(0);
  return good;
}

static int keep_in(const char *file, id<MTLBinaryArchive> archive, NSData *key) {
  NSMutableData *all = [archive_bytes(archive) mutableCopy];
  if (!all)
    return 0;
  [all appendData:key];
  [all appendData:sum_of(all.bytes, all.length)];
  return replace(file, all);
}

// Files of the same name in the folders beside the file's own, if they are this user's.
static NSArray<NSString *> *same_name_beside(NSString *file) {
  NSString *folder = file.stringByDeletingLastPathComponent;
  NSString *above = folder.stringByDeletingLastPathComponent;
  NSMutableArray *all = [NSMutableArray new];
  for (NSString *name in [NSFileManager.defaultManager contentsOfDirectoryAtPath:above error:nil]) {
    NSString *other = [[above stringByAppendingPathComponent:name]
        stringByAppendingPathComponent:file.lastPathComponent];
    struct stat s;
    if (![other isEqual:file] && !stat(other.fileSystemRepresentation, &s) &&
        S_ISREG(s.st_mode) && s.st_uid == getuid())
      [all addObject:other];
  }
  return all;
}

// ---- all programs of a text -----------------------------------------------------
static int out_of_memory(void) {
  complain(@"out of memory");
  return 0;
}

static int hand_out(NSArray *states, const GpuProgram *list) {
  int i = 0;
  for (id s in states) {
    const GpuProgram *p = &list[i++];
    if (p->kernel) {
      GpuKernel *k = *p->kernel = calloc(1, sizeof *k);
      if (!k)
        return out_of_memory();
      k->state = s;
      // Threads that run together lie on two rows, not on one: neighbours more often see the same.
      NSUInteger w = k->state.threadExecutionWidth;
      NSUInteger h = k->state.maxTotalThreadsPerThreadgroup / w;
      k->group = MTLSizeMake(w / 2, MIN(h * 2, 32), 1); // higher ones were slower in light films
      continue;
    }
    GpuPainter *made = *p->painter = calloc(1, sizeof *made);
    if (!made)
      return out_of_memory();
    made->state = s;
    if (p->paint.depth) {
      MTLDepthStencilDescriptor *test = [MTLDepthStencilDescriptor new];
      test.depthCompareFunction = MTLCompareFunctionGreater;
      test.depthWriteEnabled = YES;
      made->depth = [device newDepthStencilStateWithDescriptor:test];
    }
  }
  return 1;
}

static NSArray *states_in(NSString *file, const GpuProgram *list, int n) {
  NSURL *url = [NSURL fileURLWithPath:file];
  id<MTLLibrary> code = [device newLibraryWithURL:url error:nil];
  MTLBinaryArchiveDescriptor *d = [MTLBinaryArchiveDescriptor new];
  d.url = url;
  id<MTLBinaryArchive> archive = [device newBinaryArchiveWithDescriptor:d error:nil];
  NSArray *wanted = code && archive ? all_wanted(code, list, n) : nil;
  return wanted ? states(wanted, list, archive, 1) : nil;
}

static int from_file(const char *file, NSData *key, const GpuProgram *list, int n, int keep) {
  NSString *own = @(file);
  NSData *bytes = kept(own, key);
  NSArray *made = bytes ? states_in(own, list, n) : nil;
  if (made)
    return hand_out(made, list);
  for (NSString *other in same_name_beside(own)) {
    bytes = kept(other, key);
    made = bytes ? states_in(other, list, n) : nil;
    if (made)
      return !hand_out(made, list) ? 0 : keep && !replace(file, bytes) ? 2 : 1;
  }
  return 0;
}

static int from_text(const char *text, MTLCompileOptions *o, const GpuProgram *list, int n,
                     const char *file, NSData *key) { // file: where to keep it, or 0
  id<MTLLibrary> code = compile(text, o);
  NSArray *wanted = code ? all_wanted(code, list, n) : nil;
  if (!wanted)
    return 0;
  int whole = 0;
  id<MTLBinaryArchive> archive = file ? compiled(wanted, list, &whole) : nil;
  NSArray *made = states(wanted, list, archive, 0);
  if (!made || !hand_out(made, list))
    return 0;
  if (!file)
    return 1;
  if (!whole)
    complain(@"Metal could not put all programs together");
  return whole && keep_in(file, archive, key) ? 1 : 2;
}

int gpu_programs(const char *text, const GpuDefine *defines, const GpuProgram *list, int n,
                 const char *file, int keep) {
  @autoreleasepool {
    MTLCompileOptions *o = options_with(defines);
    NSData *key = file ? key_of(text, o) : nil;
    int made = file ? from_file(file, key, list, n, keep) : 0;
    if (made)
      return made;
    if (!file || !keep)
      return from_text(text, o, list, n, 0, key);
    take_own_caches();
    made = from_text(text, o, list, n, file, key);
    leave_own_caches();
    return made;
  }
}

// ---- work -----------------------------------------------------------------------
GpuBatch *gpu_begin(void) {
  @autoreleasepool {
    GpuBatch *b = calloc(1, sizeof *b);
    id<MTLCommandBuffer> c = [queue commandBuffer];
    if (!b || !c) {
      free(b);
      return complain(@"out of memory");
    }
    b->commands = c;
    return b;
  }
}

static void close_pass(GpuBatch *b) {
  [b->kernels endEncoding];
  [b->painting endEncoding];
  b->kernels = nil;
  b->painting = nil;
}

void gpu_run(GpuBatch *b, GpuKernel *k, const GpuBound *with, int w, int h) {
  @autoreleasepool {
    if (!b->kernels) {
      close_pass(b);
      b->kernels = [b->commands computeCommandEncoder];
    }
    [b->kernels setComputePipelineState:k->state];
    for (int i = 0; i < GPU_MEMORY; i++)
      if (with->memory[i])
        [b->kernels setBuffer:(__bridge id<MTLBuffer>)with->memory[i]->own offset:0 atIndex:i];
    for (int i = 0; i < GPU_IMAGES; i++)
      if (with->image[i])
        [b->kernels setTexture:with->image[i]->texture atIndex:i];
    MTLSize group = k->group;
    if (h == 1) // else most of each group would be empty
      group = MTLSizeMake(group.width * group.height, 1, 1);
    [b->kernels dispatchThreads:MTLSizeMake(w, h, 1) threadsPerThreadgroup:group];
  }
}

void gpu_onto(GpuBatch *b, const GpuTargets *t) {
  @autoreleasepool {
    close_pass(b);
    MTLRenderPassDescriptor *d = [MTLRenderPassDescriptor new];
    MTLLoadAction start = t->clear ? MTLLoadActionClear : MTLLoadActionLoad;
    for (int i = 0; i < GPU_TARGETS; i++) {
      if (!t->target[i])
        continue;
      d.colorAttachments[i].texture = t->target[i]->texture;
      d.colorAttachments[i].loadAction = start;
      d.colorAttachments[i].storeAction = MTLStoreActionStore;
      d.colorAttachments[i].clearColor = MTLClearColorMake(t->empty[i], 0, 0, 0);
    }
    if (t->depth) {
      d.depthAttachment.texture = t->depth->texture;
      d.depthAttachment.loadAction = start;
      d.depthAttachment.storeAction = MTLStoreActionStore;
      d.depthAttachment.clearDepth = 0;
    }
    b->painting = [b->commands renderCommandEncoderWithDescriptor:d];
  }
}

void gpu_draw(GpuBatch *b, GpuPainter *p, const GpuBound *with, int first, int vertices,
              int copies) {
  if (vertices <= 0 || copies <= 0)
    return;
  @autoreleasepool {
    [b->painting setRenderPipelineState:p->state];
    if (p->depth)
      [b->painting setDepthStencilState:p->depth];
    for (int i = 0; i < GPU_MEMORY; i++)
      if (with->memory[i]) {
        id<MTLBuffer> m = (__bridge id<MTLBuffer>)with->memory[i]->own;
        [b->painting setVertexBuffer:m offset:0 atIndex:i];
        [b->painting setFragmentBuffer:m offset:0 atIndex:i];
      }
    for (int i = 0; i < GPU_IMAGES; i++)
      if (with->image[i]) {
        [b->painting setVertexTexture:with->image[i]->texture atIndex:i];
        [b->painting setFragmentTexture:with->image[i]->texture atIndex:i];
      }
    [b->painting drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:first
                    vertexCount:vertices
                  instanceCount:copies];
  }
}

void gpu_send(GpuBatch *b) {
  close_pass(b);
  [b->commands commit];
}

// Another drawing brought the chip down, of this program or another one. Metal has no number for
// it, only this name in its text.
static int is_victim(NSError *e) {
  return [e.localizedDescription containsString:@"InnocentVictim"];
}

// Those that plain_words() says to start again after.
static int is_passing(NSError *e) {
  NSString *metal = e.localizedDescription;
  return is_victim(e) || [metal containsString:@"ImpactingInteractivity"] ||
         [metal containsString:@"SubmissionsIgnored"];
}

static NSString *plain_words(NSError *e) {
  NSString *metal = e.localizedDescription, *plain = nil;
  if (is_victim(e))
    plain = @"another program made the graphics chip start anew, and a drawing was lost. "
            @"Nothing is wrong with the film: start it again";
  else if ([metal containsString:@"ImpactingInteractivity"])
    plain = @"macOS stopped a drawing on the graphics chip because the screen could not keep up: "
            @"start it again, or draw smaller";
  else if ([metal containsString:@"SubmissionsIgnored"])
    plain = @"macOS takes no more drawings for the graphics chip from this program, after faults "
            @"before: start it again";
  else if (e.code == MTLCommandBufferErrorTimeout)
    plain = @"a drawing took too long, and macOS stopped the graphics chip: draw smaller, or with "
            @"the C engine";
  else if (e.code == MTLCommandBufferErrorOutOfMemory)
    plain = @"the graphics chip ran out of memory: close other programs, or draw smaller";
  else
    return [NSString stringWithFormat:@"the graphics chip failed: %@", metal ?: @"no reason given"];
  return [NSString stringWithFormat:@"%@ (Metal: %@)", plain, metal];
}

// The first batch that failed tells why. But if it was only a victim, one after it may be the one
// that brought the chip down.
static void note_failure(NSError *e) {
  static int failed, victim;
  if (!failed || (victim && !is_victim(e))) {
    complain(plain_words(e));
    passes = is_passing(e);
  }
  victim = failed ? victim && is_victim(e) : is_victim(e);
  failed = 1;
}

double gpu_wait(GpuBatch *b) {
  @autoreleasepool {
    id<MTLCommandBuffer> c = b->commands;
    [c waitUntilCompleted];
    double seconds = c.GPUEndTime - c.GPUStartTime;
    if (c.status != MTLCommandBufferStatusCompleted) {
      note_failure(c.error);
      seconds = -1;
    }
    b->commands = nil;
    free(b);
    return seconds;
  }
}

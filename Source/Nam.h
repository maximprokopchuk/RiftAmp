#pragma once
// Independent mono reader for the Neural Amp Modeler .nam format.
// See docs/NAM.md for supported configurations, timing and test procedure.
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace rift {
class Nam {
    using Json = juce::var;
    using Vec = std::vector<float>;
    static constexpr int width = 32;
    static void require(bool ok, const char* message = "Invalid NAM configuration") {
        if (!ok) throw message;
    }
    static double number(const Json& value) {
        require(value.isInt() || value.isInt64() || value.isDouble(), "Expected a number in NAM");
        const double x = value;
        require(std::isfinite(x), "Invalid numeric value in NAM");
        return x;
    }
    static int dimension(const Json& value, int limit = width) {
        const double x = number(value);
        require(x >= 1 && x <= limit && x == std::floor(x), "Invalid or unsupported NAM dimensions");
        return int(x);
    }
    static bool flag(const Json& v) {
        require(v.isBool());
        return bool(v);
    }
    static int lengthOf(const Json& v, int maximum) {
        require(v.isArray() && v.size() > 0 && v.size() <= maximum, "Invalid NAM array size");
        return v.size();
    }
    static Json perLayer(const Json& v, int i, int count) {
        if (!v.isArray()) return v;
        require(v.size() == count);
        return v[i];
    }
    static Json parse(const char* data, size_t length) {
        require(data && length && length <= 8388608, "Missing or oversized NAM (8 MiB maximum)");
        // Bound recursion before JUCE walks the JSON. Reject embedded NULs and trailing objects.
        require(!std::memchr(data, 0, length) && juce::CharPointer_UTF8::isValidString(data, int(length)),
                "NAM must be UTF-8 JSON");
        int depth = 0, entries = 0, keys = 0;
        const auto digit = [=](size_t i) { return i < length && data[i] >= '0' && data[i] <= '9'; };
        bool quoted = false, ended = false;
        for (size_t i = 0; i < length; ++i) {
            char c = data[i];
            if (quoted) {
                if (c == '\\') ++i;
                else if (c == '"') quoted = false;
                continue;
            }
            if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
            require(!ended && (depth || c == '{'), "Invalid NAM JSON");
            if (c == ',' || c == '[' || c == '{') require(++entries <= 100000, "NAM array limit exceeded");
            if (c == ':') require(++keys <= 4096, "NAM object limit exceeded");
            require(c != '\'', "Invalid NAM JSON");
            if (c == '-' || digit(i)) {
                // Keep JUCE's signed integer accumulator and exponent bounded.
                size_t start = i + (c == '-' ? 1 : 0), j = start;
                while (digit(j)) ++j;
                require(j > start && j-start <= 18 && (j == start+1 || data[start] != '0'), "Invalid NAM number");
                if (j < length && data[j] == '.') {
                    require(digit(++j), "Invalid NAM fraction");
                    while (digit(j)) ++j;
                }
                if (j < length && (data[j] == 'e' || data[j] == 'E')) {
                    ++j;
                    if (j < length && (data[j] == '+' || data[j] == '-')) ++j;
                    const size_t exponent = j;
                    while (digit(j)) ++j;
                    require(j > exponent && j-exponent <= 3, "Invalid NAM exponent");
                }
                i = j-1;
                continue;
            }
            if (c == '"') quoted = true;
            if (c == '{' || c == '[') require(++depth <= 32, "NAM nesting limit exceeded");
            if (c == '}' || c == ']') ended = --depth == 0;
        }
        Json root;
        require(ended && juce::JSON::parse(juce::String::fromUTF8(data, int(length)), root).wasOk()
                && root.isObject(), "Invalid NAM JSON");
        return root;
    }

    struct Weights {
        const Json& values;
        int n, pos = 0, historyLeft = 2097152;
        explicit Weights(const Json& v) : values(v), n(lengthOf(v, 65536)) {}
        float take() {
            require(pos < n, "Truncated NAM weights");
            double x = number(values[pos++]);
            require(std::abs(x) <= 1.e5, "Out-of-range NAM weight");
            return float(x);
        }
        void read(Vec& dest, int size) {
            dest.resize(size);
            for (float& x : dest) x = take();
        }
    };

    // Store each output vector contiguously, so one input broadcasts to SIMD lanes.
    template<int N>
    static void accumulate(const float* w, const float* x, float* y, int count) noexcept {
        float a[N];
        std::copy_n(y, N, a);
        for (int i = 0; i < count; ++i, w += N)
            for (int j = 0; j < N; ++j) a[j] += x[i] * w[j];
        std::copy_n(a, N, y);
    }
    struct Matrix {
        int inputs = 0, outputs = 0, taps = 1;
        Vec weights, bias;
        void init(Weights& stream, int in, int out, bool hasBias, int kernel = 1) {
            inputs = in; outputs = out; taps = kernel;
            weights.resize(in * out * taps);
            for (int j = 0; j < out; ++j)
                for (int i = 0; i < in; ++i)
                    for (int k = 0; k < taps; ++k)
                        weights[(k * in + i) * out + j] = stream.take();
            bias.assign(outputs, 0.f);
            if (hasBias) stream.read(bias, outputs);
        }
        void add(const float* x, float* y, int k = 0) const noexcept {
            const float* w = weights.data() + k * inputs * outputs;
            switch (outputs) {
                case 16: return accumulate<16>(w,x,y,inputs);
                case 12: return accumulate<12>(w,x,y,inputs);
                case 8:  return accumulate<8>(w,x,y,inputs);
                case 6:  return accumulate<6>(w,x,y,inputs);
                case 4:  return accumulate<4>(w,x,y,inputs);
                case 3:  return accumulate<3>(w,x,y,inputs);
                case 2:  return accumulate<2>(w,x,y,inputs);
                case 1:  return accumulate<1>(w,x,y,inputs);
            }
            for (int i = 0; i < inputs; ++i, w += outputs)
                for (int j = 0; j < outputs; ++j) y[j] += x[i] * w[j];
        }
        void apply(const float* x, float* y) const noexcept {
            std::copy_n(bias.data(), outputs, y);
            add(x, y);
        }
    };
    struct Conv : Matrix {
        Vec history;
        int position = 0, stride = 0;
        void setup(Weights& w, int in, int out, bool hasBias, int kernel, int dilation) {
            init(w, in, out, hasBias, kernel);
            stride = in * dilation;
            const int size = stride * (taps - 1);
            w.historyLeft -= size;
            require(w.historyLeft >= 0, "NAM history exceeds memory limit");
            history.resize(size);
        }
        void run(const float* input, float* out, bool prime) noexcept {
            std::copy_n(bias.data(), outputs, out);
            if (taps > 1) {
                const int size = int(history.size());
                if (prime) // Exact steady state for constant input, even for long dilations.
                    for (int j = 0; j < size; j += inputs) std::copy_n(input, inputs, history.data() + j);
                int p = position;
                for (int k = 0; k < taps - 1; ++k) {
                    add(history.data() + p, out, k);
                    p += stride;
                    if (p >= size) p -= size;
                }
                std::copy_n(input, inputs, history.data() + position);
                position += inputs;
                if (position == size) position = 0;
            }
            add(input, out, taps - 1);
        }
    };

    // Seventh convergent of Lambert's continued fraction at x/2, followed
    // by the double-angle identity. Independent channels vectorize together.
    static float squash(float x) noexcept {
        float a=std::clamp(x,-10.f,10.f)*.5f;
        const float u=a*a;
        const float p=a*(135135.f+u*(17325.f+u*(378.f+u)));
        const float q=135135.f+u*(62370.f+u*(3150.f+28.f*u));
        return (2.f*p*q)/(p*p+q*q);
    }
    static float sigmoid(float x) noexcept { return 1.f / (1.f + std::exp(-x)); }
    struct Activation {
        enum Kind { tanhType, relu, logistic, silu, linear, softsign, hardtanh } kind = tanhType;
        float slope = 0;
        void setup(const Json& v) {
            const auto s = (v.isObject() ? v["type"] : v).toString();
            if (s == "Tanh") kind = tanhType;
            else if (s == "ReLU") kind = relu;
            else if (s == "LeakyReLU") {
                kind = relu;
                slope = float(number(v.getProperty("negative_slope", 0.01)));
                require(std::abs(slope) <= 10.f);
            } else if (s == "Sigmoid") kind = logistic;
            else if (s == "SiLU") kind = silu;
            else if (s == "Identity") kind = linear;
            else if (s == "Softsign") kind = softsign;
            else if (s == "Hardtanh" && v["min_val"].isVoid() && v["max_val"].isVoid()) kind = hardtanh;
            else require(false, "Unsupported NAM activation");
        }
        void apply(float* v, int n) const noexcept {
            switch (kind) {
                case tanhType: for (int i=0;i<n;++i) v[i]=squash(v[i]); break;
                case relu: for (int i=0;i<n;++i) if (v[i]<0) v[i]*=slope; break;
                case logistic: for (int i=0;i<n;++i) v[i]=sigmoid(v[i]); break;
                case silu: for (int i=0;i<n;++i) v[i]*=sigmoid(v[i]); break;
                case softsign: for (int i=0;i<n;++i) v[i]/=1.f+std::abs(v[i]); break;
                case hardtanh: for (int i=0;i<n;++i) v[i]=std::clamp(v[i],-1.f,1.f); break;
                case linear: break;
            }
        }
    };
    struct Layer {
        Conv conv;
        Matrix residual;
        Vec condition;
        Activation activation, secondary;
        bool gated = false;
        void run(float* state, float x, float* sum, bool prime) noexcept {
            alignas(16) float z[2*width], delta[width];
            conv.run(state, z, prime);
            const int n = conv.inputs;
            for (int j = 0; j < conv.outputs; ++j) z[j] += x * condition[j];
            activation.apply(z, n);
            if (gated) {
                secondary.apply(z+n,n);
                for (int j=0;j<n;++j) z[j] *= z[n+j];
            }
            residual.apply(z, delta);
            for (int j=0;j<n;++j) {
                sum[j] += z[j];
                state[j] += delta[j];
            }
        }
    };
    struct Stack {
        Matrix project;
        std::vector<Layer> layers;
        Conv head;
        void setup(Weights& w, const Json& cfg, int input, int previous) {
            const int channels = dimension(cfg["channels"]);
            require(dimension(cfg["input_size"]) == input && dimension(cfg["condition_size"]) == 1
                    && (!previous || previous == channels), "Invalid NAM WaveNet connections");
            require(dimension(cfg.getProperty("bottleneck", channels)) == channels
                    && dimension(cfg.getProperty("groups_input",1)) == 1
                    && dimension(cfg.getProperty("groups_input_mixin",1)) == 1
                    && flag(cfg["layer1x1"].getProperty("active",true))
                    && dimension(cfg["layer1x1"].getProperty("groups",1)) == 1
                    && !flag(cfg["head1x1"].getProperty("active",false)), "Unsupported NAM layer layout");
            for (auto key : {"conv_pre_film","conv_post_film","input_mixin_pre_film","input_mixin_post_film",
                             "activation_pre_film","activation_post_film","layer1x1_post_film","head1x1_post_film"})
                require(!flag(cfg[key].getProperty("active",false)), "NAM FiLM layers are unsupported");
            const int n = lengthOf(cfg["dilations"], 64);
            const bool multi = cfg["kernel_sizes"].isArray();
            require(multi ? cfg["kernel_size"].isVoid() && cfg["kernel_sizes"].size()==n
                          : cfg["kernel_sizes"].isVoid());
            project.init(w,input,channels,false);
            layers.resize(n);
            for (int i=0;i<n;++i) {
                auto& l = layers[i];
                l.activation.setup(perLayer(cfg["activation"],i,n));
                if (!cfg["gating_mode"].isVoid()) {
                    auto mode=perLayer(cfg["gating_mode"],i,n).toString();
                    require(mode=="none" || mode=="gated", "Unsupported NAM gating mode");
                    l.gated=mode=="gated";
                } else l.gated=flag(cfg.getProperty("gated",false));
                if (l.gated) l.secondary.setup(perLayer(cfg.getProperty("secondary_activation","Sigmoid"),i,n));
                const int kernel = dimension(multi ? cfg["kernel_sizes"][i] : cfg["kernel_size"],32);
                l.conv.setup(w,channels,l.gated?2*channels:channels,true,kernel,dimension(cfg["dilations"][i],65536));
                w.read(l.condition,l.conv.outputs);
                l.residual.init(w,channels,channels,true);
            }
            const auto& h=cfg["head"];
            if (h.isVoid()) head.setup(w,channels,dimension(cfg["head_size"]),flag(cfg["head_bias"]),1,1);
            else head.setup(w,channels,dimension(h["out_channels"]),flag(h["bias"]),dimension(h["kernel_size"]),
                            dimension(h.getProperty("head_dilation",1),65536));
        }
    };
    std::vector<Stack> stacks;
    float scale = 1;
    float wave(float x, bool prime=false) noexcept {
        alignas(16) float state[width], input[width], sum[width]{};
        input[0]=x;
        for (auto& s : stacks) {
            s.project.apply(input,state);
            for (auto& layer : s.layers) layer.run(state,x,sum,prime);
            std::copy_n(state,s.project.outputs,input);
            // The projected skip sum seeds the next stack, separate from the residual state.
            float projection[width];
            s.head.run(sum,projection,prime);
            std::copy_n(projection,s.head.outputs,sum);
        }
        return sum[0]*scale;
    }

    struct Cell {
        Matrix gates;
        Vec state, memory;
        int in=0, hidden=0;
        const float* run(const float* x) noexcept {
            float values[4*width];
            std::copy_n(x,in,state.data());
            gates.apply(state.data(),values);
            float* output=state.data()+in;
            for (int j=0;j<hidden;++j) {
                memory[j]=sigmoid(values[j+hidden])*memory[j]+sigmoid(values[j])*std::tanh(values[j+2*hidden]);
                output[j]=sigmoid(values[j+3*hidden])*std::tanh(memory[j]);
            }
            return output;
        }
    };
    std::vector<Cell> cells;
    Matrix readout;
    Vec impulse, delay;
    int cursor=0;
    float dc=0;
    float process(float x) noexcept {
        if (!stacks.empty()) return wave(x);
        if (!cells.empty()) {
            const float* p=&x;
            for (auto& cell:cells) p=cell.run(p);
            float y=readout.bias[0];
            accumulate<1>(readout.weights.data(),p,&y,readout.inputs);
            return y;
        }
        if (impulse.empty()) return x;
        const int n=int(impulse.size());
        if (!cursor) cursor=n;
        --cursor;
        delay[cursor]=delay[cursor+n]=x;
        float out=dc;
        for (int i=0;i<n;++i) out+=impulse[i]*delay[cursor+i];
        return out;
    }

    // Two fractional-delay FIRs preserve the model's training rate. The output
    // filter compensates for phase so their total delay is an integer host sample count.
    struct Converter {
        static constexpr int phases=512, capacity=256;
        float ring[capacity]{};
        int pos=0, taps=0;
        Vec table;
        void init(double centre, double direction, double ratio, float initial) {
            const double pi=3.14159265358979323846;
            const double radius=centre-1, cutoff=.93*(std::min)(1.0,ratio);
            taps=int(std::ceil(2*centre))+1;
            require(taps<=capacity, "Unsupported NAM sample rate ratio");
            std::fill_n(ring,capacity,initial);
            table.resize((phases+1)*taps);
            for (int p=0;p<=phases;++p) {
                float* row=table.data()+p*taps;
                double total=0;
                for (int j=0;j<taps;++j) {
                    const double d=j-centre-direction*p/phases;
                    const double u=pi*d/radius;
                    const double window=std::abs(d)<radius ? .42+.5*std::cos(u)+.08*std::cos(2*u) : 0.;
                    const double sinc=std::abs(d)<1.e-10 ? cutoff : std::sin(pi*d*cutoff)/(pi*d);
                    row[j]=float(window*sinc);
                    total+=row[j];
                }
                for (int j=0;j<taps;++j) row[j]/=float(total);
            }
        }
        void push(float x) noexcept {
            pos=(pos+capacity-1)&(capacity-1);
            ring[pos]=x;
        }
        float sample(double fraction) const noexcept {
            const double p=std::clamp(fraction,0.,1.)*phases;
            const int a=(std::min)(int(p),phases-1);
            const float m=float(p-a);
            const float* w=table.data()+a*taps;
            float y=0;
            for (int j=0;j<taps;++j)
                y+=ring[(pos+j)&(capacity-1)]*(w[j]+m*(w[j+taps]-w[j]));
            return y;
        }
    };
    Converter toModel, toHost;
    double hostHz=0, modelHz=0, phase=0;
    int latency=0;

    static double rateOf(const Json& root) {
        const double hz=number(root.getProperty("sample_rate",48000));
        require(hz>=32000 && hz<=192000, "Unsupported NAM sample rate");
        return hz;
    }
    void initialise(const Json& root, double rate, bool nested=false) {
        require(rate>=32000 && rate<=192000, "Unsupported host sample rate");
        hostHz=rate;
        modelHz=rateOf(root);
        const auto version=root["version"].toString();
        require((version.startsWith("0.5.") || version.startsWith("0.6.") || version.startsWith("0.7."))
                && version.length()>4 && version.substring(4).containsOnly("0123456789"), "Unsupported NAM version");
        const auto arch=root["architecture"].toString();
        const auto& cfg=root["config"];
        require(cfg.isObject() && root["weights"].isArray());
        if (arch=="SlimmableContainer") {
            require(!nested && !root["weights"].size(), "Unsupported NAM container");
            const auto& choices=cfg["submodels"];
            const auto& full=choices[lengthOf(choices,16)-1];
            require(number(full["max_value"])==1. && rateOf(full["model"])==modelHz,
                    "Invalid full-size NAM submodel");
            initialise(full["model"],rate,true);
            return;
        }
        require(dimension(cfg.getProperty("in_channels",1))==1 && dimension(cfg.getProperty("out_channels",1))==1,
                "Only mono NAM models are supported");
        Weights w(root["weights"]);
        if (arch=="WaveNet") {
            require(std::abs(number(cfg["head_scale"])) <= 1.e5, "Invalid NAM head scale");
            require(cfg["head"].isVoid() && cfg["condition_dsp"].isVoid(), "Unsupported NAM head or condition DSP");
            const auto& layers=cfg["layers"];
            stacks.resize(lengthOf(layers,8));
            int in=1, previous=0;
            for (int j=0;j<layers.size();++j) {
                auto& s=stacks[j];
                s.setup(w,layers[j],in,previous);
                in=s.project.outputs;
                previous=s.head.outputs;
            }
            require(previous==1, "Only mono NAM models are supported");
            scale=w.take(); // The serialized final weight is authoritative.
        } else if (arch=="LSTM") {
            require(dimension(cfg["input_size"])==1, "Only mono NAM models are supported");
            int in=1, hidden=dimension(cfg["hidden_size"]);
            cells.resize(dimension(cfg["num_layers"],4));
            for (auto& c:cells) {
                c.in=in; c.hidden=hidden;
                c.gates.init(w,in+hidden,4*hidden,true);
                c.state.resize(in+hidden);
                for (int i=0;i<hidden;++i) c.state[in+i]=w.take();
                w.read(c.memory,hidden);
                in=hidden;
            }
            readout.init(w,hidden,1,true);
        } else if (arch=="Linear") {
            w.read(impulse,dimension(cfg["receptive_field"],8192));
            if (flag(cfg["bias"])) dc=w.take();
            delay.resize(2*impulse.size());
        } else require(false,"Unsupported NAM architecture (use WaveNet, LSTM or Linear)");
        require(w.pos==w.n, "Unexpected extra NAM weights");

        float initial=dc;
        if (!stacks.empty()) initial=wave(0.f,true);
        if (!cells.empty()) {
            const int frames=int(modelHz*.5);
            for (int i=0;i<frames;++i) initial=process(0.f);
        }
        require(std::isfinite(initial) && std::abs(initial)<16.f, "Unstable NAM output on silence");
        if (modelHz!=hostHz) {
            const double ratio=modelHz/hostHz;
            const int half=int(std::ceil(12.*(std::max)(1.,1./ratio)));
            latency=2*half;
            toModel.init(half,1,ratio,0.f);
            toHost.init(half*ratio,-1,1./ratio,initial);
        }
    }
public:
    // Non-realtime. A rejected file leaves any previously prepared model intact.
    bool load(const void* bytes, size_t length, double hostRate, std::string& error) {
        error.clear();
        try {
            Nam next;
            next.initialise(parse(static_cast<const char*>(bytes),length),hostRate);
            *this=std::move(next);
            return true;
        } catch (const char* reason) { error=reason; }
          catch (...) { error="Could not read NAM file"; }
        return false;
    }
    double modelRate() const noexcept { return modelHz; }
    int latencySamples() const noexcept { return latency; }
    float tick(float x) noexcept {
        if (!std::isfinite(x)) x=0;
        float y;
        if (!latency) y=process(x);
        else {
            toModel.push(x);
            phase+=modelHz;
            while (phase>=hostHz) {
                phase-=hostHz;
                toHost.push(process(toModel.sample(phase/modelHz)));
            }
            y=toHost.sample(phase/hostHz);
        }
        return std::isfinite(y) ? std::clamp(y,-16.f,16.f) : 0.f;
    }
};
}

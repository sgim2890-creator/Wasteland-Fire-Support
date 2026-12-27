// Read-only first-person scene lookup from Sixth. Never edit pose or camera.
struct Arm
{
    inline static ReadRegions readable{};
    using T = pd04::Transform;
    using V = pd04::Vec;
    using B = pd04::Basis;
    struct Native
    {
        V x;
        float a;
        V y;
        float b;
        V z;
        float c;
        V p;
        float scale;
    };
    static_assert(sizeof(Native) == 64);
    template <class X = P> static X &mem(P n, int offset = 0)
    {
        return *reinterpret_cast<X *>(n + offset);
    }
    static P base()
    {
        return P(GetModuleHandleW(nullptr));
    }
    static P lookup(P n, const char *name, P &key)
    {
        if (!readable.has(n,0xb0) || !readable.has(mem(n),0x2f*8))
            return 0;
        if (!key)
            reinterpret_cast<P (*)(P *, const char *)>(base() + 0x167c1e0)(&key, name);
        auto fn = mem(mem(n), 0x2e * 8);
        if (!key || !executable(fn) || fn < base() || fn >= base() + 0x2440000)
            return 0;
        return reinterpret_cast<P (*)(P, P *)>(fn)(n, &key);
    }
    static bool under(P child, P parent)
    {
        for (int i = 0; i < 40 && readable.has(child,0x30); i++, child = mem(child, 0x28))
            if (child == parent)
                return true;
        return false;
    }
    static T read(P node, int off = 0x70)
    {
        if(!readable.has(node,off+sizeof(Native)))return {{},{},0};
        auto a = mem<Native>(node, off);
        return {{a.x, a.y, a.z}, a.p, a.scale};
    }
    static P root()
    {
        auto p = mem(base() + 0x32dd370);
        return p ? mem(p, 0xb78) : 0;
    }

    // WTA scene path, verified from the current skeleton on every use.
    struct Path
    {
        struct Edge
        {
            P parent, child;
            U index;
        };
        Edge links[32]{};
        U count = 0;
        P resolve(P root) const
        {
            if (!root || !count)
                return 0;
            for (U i = count; i > 0; --i)
            {
                auto e = links[i - 1];
                if (e.parent != root || !readable.has(root,0x138))
                    return 0;
                P children = mem(root, 0x128);
                if (!readable.has(children,(e.index+1)*8ull) || e.index >= mem<uint16_t>(root, 0x132) ||
                    e.index >= mem<uint16_t>(root, 0x130))
                    return 0;
                root = mem(children, e.index * 8);
                if (root != e.child || !readable.has(root,0xb0) || mem(root, 0x28) != e.parent)
                    return 0;
            }
            return root;
        }
        bool capture(P root, P child)
        {
            count = 0;
            while (child && child != root && count < 32)
            {
                if(!readable.has(child,0xb0))return false;
                P parent = mem(child, 0x28);
                if (!readable.has(parent,0x138))
                    return false;
                P children = mem(parent, 0x128);
                U n = mem<uint16_t>(parent, 0x132);
                if (!readable.has(children,n*8ull) || n > 512 || n > mem<uint16_t>(parent, 0x130))
                    return false;
                U i = 0;
                while (i < n && mem(children, i * 8) != child)
                    ++i;
                if (i == n)
                    return false;
                links[count++] = {parent, child, i};
                child = parent;
            }
            return count && child == root;
        }
    };
    Path posePath, padPath, screenPath, eyePath;
    static P locate(P fp, int i)
    {
        static P padKeys[6]{};
        static const char *padNames[] = {"PipboyRoot", "PipboyBody", "Screen",
                                      "Camera",     "LArm_Hand",  "RArm_Hand"};
        return lookup(fp, padNames[i - 1], padKeys[i - 1]);
    }
    static bool first()
    {
        auto cam = mem(base() + 0x30e6e58);
        return cam && mem(cam, 0x28) && mem(cam, 0x28) == mem(cam, 0xe0);
    }
};
#include "ScreenTracker.inc"
ScreenTracker tracker;
bool projectScreen(float aspect)
{
    __try
    {
        return tracker.track(aspect);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        tracker.reason="invalid scene reference";return false;
    }
}

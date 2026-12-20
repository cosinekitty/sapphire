#pragma once
#include <atomic>
#include <cinttypes>
#include <mutex>
#include <vector>
#include <string>
#include "chaos.hpp"
#include "sapphire_calcparser.hpp"

namespace Sapphire
{
    using prog_calc_t = RealCalculator<double>;

    template <typename payload_t>
    struct TranslateResult
    {
        payload_t payload{};
        std::string message;

        bool success() const
        {
            return message.empty();
        }

        bool failure() const
        {
            return !success();
        }

        static TranslateResult Success(payload_t payload)
        {
            TranslateResult result;
            result.payload = payload;
            return result;
        }

        static TranslateResult Fail(std::string message)
        {
            TranslateResult result;
            result.message = message;
            return result;
        }
    };

    using PostfixResult = TranslateResult<std::string>;


    struct BytecodeInstruction      // reg[r] = reg[a]*reg[b] + reg[c]
    {
        uint8_t     r = 0;      // result index
        uint8_t     a = 0;      // a*b + c
        uint8_t     b = 0;
        uint8_t     c = 0;
    };

    using BytecodeFunction  = std::vector<BytecodeInstruction>;
    using BytecodeRegisters = std::vector<double>;

    struct BytecodeLiteral
    {
        int r = -1;     // assigned register index
        double c = 0;   // constant value stored in that register

        explicit BytecodeLiteral(uint8_t registerIndex, double constantValue)
            : r(static_cast<int>(registerIndex))
            , c(ValidateConstant(constantValue))
            {}

        static double ValidateConstant(double x)
        {
            if (!std::isfinite(x))
                throw CalcError("Non-finite constant literal encountered in compiled expression.");
            return x;
        }
    };

    struct BytecodeProgram
    {
        static constexpr int MaxRegisterCount = 0x100;      // register indexes must fit in 8 bits

        BytecodeFunction    func;
        BytecodeRegisters   reg;
        std::vector<int> registerForSymbol;
        std::vector<int> outputs;                   // list of register indices for the calculation results
        std::vector<BytecodeLiteral> literals;      // list of numeric constants, mapped to register indexes
        uint32_t lowercaseVarsMask = 0;
        uint32_t exclusiveVarsMask = 0xffffffff;

        explicit BytecodeProgram()
        {
            registerForSymbol.resize(0x80);              // cover every ASCII character value
            reg.reserve(MaxRegisterCount);      // maximum possible size; prevent any reallocations later.
            initialize();
        }

        void initialize()
        {
            func.clear();
            reg.clear();
            outputs.clear();
            literals.clear();
            for (int& v : registerForSymbol)
                v = -1;
            lowercaseVarsMask = 0;
        }

        void printRegisters() const
        {
            printf("    REGISTERS:\n");
            const int nRegisters = static_cast<int>(reg.size());
            for (int r = 0; r < nRegisters; ++r)
            {
                printf("        [%2d] : %20.16lf", r, reg[r]);
                std::string comment = registerComment(r);
                if (comment.size())
                    printf("    // %s", comment.c_str());
                printf("\n");
            }
        }

        std::string registerComment(int r) const
        {
            if (r >= 0 && r < 0x100)
            {
                validateRegister(r);

                const int n = static_cast<int>(registerForSymbol.size());
                for (int c = 0; c < n; ++c)
                    if (r == registerForSymbol[c])
                        return std::string{static_cast<char>(c)};

                for (const BytecodeLiteral& lit : literals)
                {
                    if (r == lit.r)
                    {
                        char text[256];
                        snprintf(text, sizeof(text), "(%g)", lit.c);
                        return std::string(text);
                    }
                }

                int index = 0;
                for (int outputRegister : outputs)
                {
                    if (r == outputRegister)
                        return "out_" + std::to_string(index);
                    ++index;
                }
            }
            return "";
        }

        std::string registerDisasm(int r) const
        {
            if (std::string s = registerComment(r); s.size() > 0)
                return s;
            return "reg_" + std::to_string(r);
        }

        void printFunc() const
        {
            printf("    INSTRUCTIONS:\n");
            for (const BytecodeInstruction& inst : func)
            {
                printf("        [%2d] = [%2d]*[%2d] + [%2d]", inst.r, inst.a, inst.b, inst.c);
                auto rt = registerDisasm(inst.r);
                auto at = registerDisasm(inst.a);
                auto bt = registerDisasm(inst.b);
                auto ct = registerDisasm(inst.c);
                printf("    // %s = %s*%s + %s\n", rt.c_str(), at.c_str(), bt.c_str(), ct.c_str());
            }
        }

        void print() const
        {
            printf("\n");
            printf("PROGRAM:\n");
            printRegisters();
            printFunc();
            printf("\n");
        }

        int setVar(char name, double value)
        {
            const int r = variableRegister(name);
            reg[r] = value;
            return r;
        }

        int compile(calc_expr_t expr)
        {
            const int resultRegister = gencode(expr, 0);
            outputs.push_back(resultRegister);
            return resultRegister;
        }

        void run()
        {
            for (const BytecodeInstruction& inst : func)
                reg[inst.r] = reg[inst.a]*reg[inst.b] + reg[inst.c];
        }

        void validate() const;
        bool isConstantExpression(double& value, const calc_expr_t& expr) const;

        static inline uint32_t LowercaseMask(char c)
        {
            return (c >= 'a' && c <= 'z') ? (1u << (c - 'a')) : 0;
        }

        static inline bool IsLowercaseVarUsed(uint32_t mask, uint32_t c)
        {
            return 0 != (mask & LowercaseMask(c));
        }

        uint32_t lowercaseVariables() const
        {
            return lowercaseVarsMask;
        }

        bool isLowercaseVarUsed(char c) const
        {
            return IsLowercaseVarUsed(lowercaseVarsMask, c);
        }

        void setExclusiveVars(const char *varlist)
        {
            exclusiveVarsMask = 0;
            if (varlist)
                for (int i = 0; varlist[i]; ++i)
                    exclusiveVarsMask |= LowercaseMask(varlist[i]);
        }

        bool isBadVariable(char symbol) const
        {
            return 0 == (exclusiveVarsMask & BytecodeProgram::LowercaseMask(symbol));
        }

    private:
        int gencode(calc_expr_t expr, int depth);

        int allocateRegister(double value = 0.0)
        {
            const int r = static_cast<int>(reg.size());
            if (r >= MaxRegisterCount)
                throw CalcError("Ran out of registers (" + std::to_string(MaxRegisterCount) + " max).");
            reg.push_back(value);
            return r;
        }

        int literalRegister(double value)
        {
            // Search for a register where this value is already stored.
            for (const BytecodeLiteral& lit : literals)
                if (lit.c == value)
                    return lit.r;

            const int r = allocateRegister(value);
            literals.push_back(BytecodeLiteral(r, value));
            return r;
        }

        int variableRegister(char symbol)
        {
            int& r = registerForSymbol[0x7f & static_cast<unsigned>(symbol)];
            if (r < 0)
                r = allocateRegister();
            return r;
        }

        int validateRegister(int r) const
        {
            if (r < 0 || r >= static_cast<int>(reg.size()))
                throw CalcError("Register index is out of range: " + std::to_string(r));
            return r;
        }

        int emit(int r, int a, int b, int c)
        {
            BytecodeInstruction inst;
            inst.r = validateRegister(r);
            inst.a = validateRegister(a);
            inst.b = validateRegister(b);
            inst.c = validateRegister(c);
            func.push_back(inst);
            return r;
        }
    };

    using BytecodeResult = TranslateResult<BytecodeProgram>;


    struct KnobParameterMapping
    {
        // The default mapping is an identity operator:  paramValue(x) == x.
        double center = 0;
        double spread = 1;
        double fallback = NAN;

        double paramValue(double knob) const
        {
            const double x = std::clamp<double>(knob, -1, +1);
            return center + x*spread;
        }

        double fallbackValue() const
        {
            return std::isfinite(fallback) ? fallback : center;
        }

        void initialize()
        {
            center = 0;
            spread = 1;
            fallback = NAN;
        }
    };


    class ProgLogger
    {
    public:
        virtual void log(const char* func, const char* what) = 0;
    };


    class ProgOscillator : public ChaoticOscillator
    {
    public:
        static constexpr int ParamCount = 4;        // knobs are 'a', 'b', 'c', 'd'.
        static constexpr int InputCount = 3;        // input variables are 'x', 'y', 'z'.
        KnobParameterMapping knobMap[ProgOscillator::ParamCount];
        mutable ProgLogger* logger = nullptr;

    private:
        mutable BytecodeProgram prog;       // a single program that calculates vx, vy, and vz.

        int paramRegister[ParamCount]{};
        int inputRegister[InputCount]{};

        // The installed program `prog` is owned by the audio thread.
        // The UI thread must never modify it directly, because the audio thread
        // could be running it at the same time. Instead, the UI thread compiles
        // a new program into `pendingProg` while holding `pendingMutex`, then sets
        // `isPendingReady`. The audio thread later swaps it in by calling installPendingProgram().
        BytecodeProgram pendingProg;
        int pendingParamRegister[ParamCount]{};
        int pendingInputRegister[InputCount]{};
        std::mutex pendingMutex;
        std::atomic<bool> isPendingReady{false};

        // A copy of the installed program's lowercase variable mask,
        // so the UI thread can safely find out which variables are in use.
        std::atomic<uint32_t> installedVarsMask{0};

        static int ValidateParamIndex(int index)
        {
            if (index >= 0 && index < ParamCount)
                return index;
            throw CalcError(std::string("parameter index is out of range: ") + std::to_string(index));
        }

        void reportException(const char *func, const char *what) const
        {
            if (logger)
                logger->log(func, what);
        }

    protected:
        SlopeVector slopes(double x, double y, double z) const override;

    public:
        explicit ProgOscillator(
            double _max_dt = 0.01,
            double _x0 = 0.11, double _y0 = 0.12, double _z0 = 0.13,
            double _xmin = +10, double _xmax = -10,     // backwards to disable scaling
            double _ymin = +10, double _ymax = -10,
            double _zmin = +10, double _zmax = -10,
            double _xVelScale = 1, double _yVelScale = 1, double _zVelScale = 1
        )
        : ChaoticOscillator(
            _max_dt,
            _x0, _y0, _z0,
            _xmin, _xmax,
            _ymin, _ymax,
            _zmin, _zmax,
            _xVelScale, _yVelScale, _zVelScale)
        {
            resetProgram();
            ProgOscillator_initialize();
        }

        void initialize() override
        {
            ChaoticOscillator::initialize();
            ProgOscillator_initialize();
        }

        void ProgOscillator_initialize()
        {
            dilate = 1;

            for (int i=0; i < ProgOscillator::ParamCount; ++i)
                knobMap[i].initialize();
        }

        void updateParameters() override;

        int getModeCount() const override
        {
            return 4;
        }

        const char* getModeName(int m) const override
        {
            switch (m)
            {
            case 0:  return "Alpha (a)";
            case 1:  return "Bravo (b)";
            case 2:  return "Charlie (c)";
            case 3:  return "Delta (d)";
            default: return "";
            }
        }

        bool isModeEnabled(int mode) const override
        {
            return
                ChaoticOscillator::isModeEnabled(mode)
                && BytecodeProgram::IsLowercaseVarUsed(installedVarsMask.load(), 'a' + mode);
        }

        void initProgram(BytecodeProgram& p, int pReg[ParamCount], int iReg[InputCount]) const
        {
            p.initialize();

            pReg[0] = p.setVar('a', 0.1);
            pReg[1] = p.setVar('b', 0.1);
            pReg[2] = p.setVar('c', 14.0);
            pReg[3] = p.setVar('d', 0.0);

            iReg[0] = p.setVar('x', x0);
            iReg[1] = p.setVar('y', y0);
            iReg[2] = p.setVar('z', z0);

            p.setExclusiveVars("abcdxyz");
        }

        void resetProgram()
        {
            // Only call this function from the thread that runs the oscillator,
            // or when that thread is known not to be running.
            initProgram(prog, paramRegister, inputRegister);
            installedVarsMask = prog.lowercaseVariables();
        }

        static BytecodeResult CompileInto(BytecodeProgram& p, const std::string& infix)
        {
            try
            {
                auto expr = CalcParseNumericExpression(infix);
                p.compile(expr);
                p.validate();
                return BytecodeResult::Success(p);
            }
            catch (const CalcError& ex)
            {
                return BytecodeResult::Fail(ex.what());
            }
        }

        BytecodeResult compile(std::string infix)
        {
            // Only call this function from the thread that runs the oscillator,
            // or when that thread is known not to be running.
            // Otherwise, use preparePendingProgram().
            BytecodeResult result = CompileInto(prog, infix);
            installedVarsMask = prog.lowercaseVariables();
            return result;
        }

        bool preparePendingProgram(const std::string infix[InputCount], std::string message[InputCount])
        {
            // Safe to call from any thread, for example the UI thread.
            // Compile a complete program for vx, vy, vz into `pendingProg`
            // without disturbing the installed program the audio thread may be running.
            // The new program takes effect when installPendingProgram() is called.
            std::lock_guard<std::mutex> lock(pendingMutex);

            initProgram(pendingProg, pendingParamRegister, pendingInputRegister);
            bool failure = false;
            for (int v = 0; v < InputCount; ++v)
            {
                BytecodeResult result = CompileInto(pendingProg, infix[v]);
                message[v] = result.message;
                if (result.failure())
                    failure = true;     // failure is sticky: keep resetting after any failure
                if (failure)
                    initProgram(pendingProg, pendingParamRegister, pendingInputRegister);
            }

            isPendingReady = true;
            return !failure;
        }

        bool installPendingProgram()
        {
            // Call this from the audio thread before running the oscillator.
            // It never blocks: if the UI thread is busy compiling, we try again next time.
            // Swapping the programs exchanges internal vector pointers without allocating memory.
            // The old program ends up in `pendingProg`, where it is freed later by another thread.
            if (!isPendingReady.load())
                return false;

            if (!pendingMutex.try_lock())
                return false;

            std::swap(prog, pendingProg);
            for (int i = 0; i < ParamCount; ++i)
                paramRegister[i] = pendingParamRegister[i];
            for (int i = 0; i < InputCount; ++i)
                inputRegister[i] = pendingInputRegister[i];
            installedVarsMask = prog.lowercaseVariables();
            isPendingReady = false;
            pendingMutex.unlock();
            return true;
        }

        double paramValue(int index) const
        {
            return prog.reg.at(paramRegister[ValidateParamIndex(index)]);
        }

        double& paramValue(int index)
        {
            return prog.reg.at(paramRegister[ValidateParamIndex(index)]);
        }

        uint32_t lowercaseVariables() const
        {
            return installedVarsMask.load();
        }

        bool isBadVariable(char symbol) const
        {
            return prog.isBadVariable(symbol);
        }
    };
}

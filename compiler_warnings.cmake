if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(_compiler_warnings
            -WCL4
            -Warc-repeated-use-of-weak
            -Wassign-enum
            -Watomic-implicit-seq-cst
            -Wc++11-extensions
            -Wcalled-once-parameter
            -Wcast-align
            -Wcast-qual
            -Wcomma
            -Wconditional-uninitialized
            -Wdate-time
            -Wdeprecated
            -Wdeprecated-implementations
            -Wdocumentation
            -Wduplicate-enum
            -Wduplicate-method-arg
            -Wduplicate-method-match
            -Wexplicit-ownership-type
            -Wextra-semi
            -Wextra-semi-stmt
            -Wformat=2
            -Wfour-char-constants
            -Wimplicit-atomic-properties
            -Wimplicit-fallthrough
            -Wimplicit-retain-self
            -Wloop-analysis
            -Wmissing-prototypes
            -Wnewline-eof
            -Wnon-gcc
            -Wnon-virtual-dtor
            -Wnullable-to-nonnull-conversion
            -Wobjc-interface-ivars
            -Wobjc-missing-property-synthesis
            -Wold-style-cast
            -Wpedantic
            -Wpragma-pack
            -Wquoted-include-in-framework-header
            -Wredundant-parens
            -Wshadow-all
            -Wstrict-prototypes
            -Wstrict-selector-match
            -Wsuggest-destructor-override
            -Wsuggest-override
            -Wswitch-enum
            -Wundeclared-selector
            -Wundef
            -Wunguarded-availability
            -Wunreachable-code-aggressive
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(_compiler_warnings
            -pedantic                   # Strict compliance to the standard is not met.
            -Wall                       # Enables most warnings.
            -Warith-conversion          # Stricter implicit conversion warnings in arithmetic operations.
            -Wc++11-extensions
            -Wcast-align                # Pointer casts which increase alignment.
            -Wcast-qual                # A pointer is cast to remove a type qualifier, or add an unsafe one.
            -Wconversion                # Implicit type conversions that may change a value.
            -Wdate-time                # Warn when encountering macros that might prevent bit-wise-identical compilations.
            -Wdeprecated
            -Wdisabled-optimization     # GCC’s optimizers are unable to handle the code effectively.
            -Wduplicated-branches       # Warn about duplicated branches in if-else statements.
            -Wduplicated-cond           # Warn about duplicated conditions in an if-else-if chain.
            -Wextra                     # Enables an extra set of warnings.
            -Wextra-semi                # Redundant semicolons after in-class function definitions.
            -Wformat=2                  # printf/scanf/strftime/strfmon format string anomalies.
            -Wimplicit-fallthrough
            -Wlogical-op                # Warn when a logical operator is always evaluating to true or false.
            -Wmisleading-indentation    # Warn when indentation does not reflect the block structure.
            -Wnon-virtual-dtor          # Non-virtual destructors are found.
            -Wnull-dereference          # Dereferencing a pointer may lead to undefined behavior.
            -Wold-style-cast           # C-style cast is used in a program.
            -Woverloaded-virtual        # Overloaded virtual function names.
            -Wredundant-decls           # Something is declared more than once in the same scope.
            -Wredundant-tags            # Redundant class-key and enum-key where it can be eliminated.
            -Wshadow                    # One variable shadows another.
            -Wsign-conversion           # Implicit conversions between signed and unsigned integers.
            -Wsign-promo                # Overload resolution chooses a promotion from unsigned to a signed type.
            -Wsuggest-final-methods     # Virtual methods that could be declared final or in an anonymous namespace.
            -Wsuggest-final-types       # Types with virtual methods that can be declared final or in an anonymous namespace.
            -Wsuggest-override          # Overriding virtual functions that are not marked with the override keyword.
            -Wswitch-enum               # A switch statement has an index of enumerated type and lacks a case.
            -Wundef                    # An undefined identifier is evaluated in an #if directive.
            -Wuninitialized
            -Wunreachable-code
            -Wunsafe-loop-optimizations # The loop cannot be optimized because the compiler cannot assume anything.
            -Wunused                    # Enable all -Wunused- warnings.
            -Wuseless-cast              # Warn about useless casts.
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(_compiler_warnings
            /permissive- # Specify standards conformance mode to the compiler.
            /w14061      # Enumerators in a switch statement not explicitly handled by case.
            /w14062      # Enumerator 'identifier' in a switch of enum 'enumeration' is not handled.
    #		/w14242      # The types are different, possible loss of data. The compiler makes the conversion.
            /w14254      # A larger bit field was assigned to a smaller bit field, possible loss of data.
            /w14263      # Member function does not override any base class virtual member function.
            /w14265      # 'class': class has virtual functions, but destructor is not virtual.
            /w14287      # 'operator': unsigned/negative constant mismatch.
            /w14289      # Loop control variable is used outside the for-loop scope.
            /w14296      # 'operator': expression is always false.
            /w14311      # 'variable' : pointer truncation from 'type' to 'type'.
            /w14545      # Expression before comma evaluates to a function which is missing an argument list.
            /w14546      # Function call before comma missing argument list.
            /w14547      # Operator before comma has no effect; expected operator with side-effect.
            /w14549      # Operator before comma has no effect; did you intend 'operator2'?
            /w14555      # Expression has no effect; expected expression with side-effect.
            /w14619      # #pragma warning: there is no warning number 'number'.
            /w14640      # 'instance': construction of local static object is not thread-safe.
            /w14826      # Conversion from 'type1' to 'type2' is sign-extended.
            /w14905      # Wide string literal cast to 'LPSTR'.
            /w14906      # String literal cast to 'LPWSTR'.
            /w14928      # Illegal copy-initialization; applied more than one user-defined conversion.
            /w15038      # Warns when member variables are initialized in a different order than declared.
            /W4          # Enable level 4 warnings.
            /wd4324      # structure was padded due to alignment specifier
            /wd4189      # local variable is initialized but not referenced
            /wd4714      # function 'function' marked as __forceinline not inlined
    )
endif()

# C++ only: the Swift targets (prototype) must not get these flags.
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:${_compiler_warnings}>")

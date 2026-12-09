#pragma once

#include "abstract/g3d/AnmObj.hh"
#include "abstract/g3d/ResCommon.hh"

#include <egg/math/Matrix.hh>
#include <egg/util/Stream.hh>

#include <array>
#include <cstddef>

// Credit: kiwi515/ogws

namespace Kinoko::Abstract::g3d {

/// @brief The result of sampling one node of a `CHR0` animation on a given frame
/// @details Kinoko only samples scale animations, so only @ref s is filled in. See
/// @ref ResAnmChr::getAnmResult().
struct ChrAnmResult {
    /// @brief The node's transform flags, which match the low bits of @ref
    /// ResAnmChr::NodeData::Flag
    enum Flag {
        FLAG_ANM_EXISTS = (1 << 0),
        FLAG_MTX_IDENT = (1 << 1),
        FLAG_ROT_TRANS_ZERO = (1 << 2),
        FLAG_SCALE_ONE = (1 << 3),
        FLAG_SCALE_UNIFORM = (1 << 4),
        FLAG_ROT_ZERO = (1 << 5),
        FLAG_TRANS_ZERO = (1 << 6),
        FLAG_PATCH_SCALE = (1 << 7),
        FLAG_PATCH_ROT = (1 << 8),
        FLAG_PATCH_TRANS = (1 << 9),

        // Maya Scale Compensation
        FLAG_SSC_APPLY = (1 << 10),
        FLAG_SSC_PARENT = (1 << 11),

        // Softimage Hierarchical Scaling
        FLAG_XSI_SCALING = (1 << 12),
    };

    /// @addr{0x800555C0}
    /// @brief Gets the sampled scale
    /// @return The sampled scale
    [[nodiscard]] EGG::Vector3f scale() const {
        return s;
    }

    u32 flags;          ///< The node's @ref Flag values
    EGG::Vector3f s;    ///< The sampled scale
    EGG::Vector3f rawR; ///< The sampled rotation, in degrees. Never set in Kinoko
    EGG::Matrix34f rt;  ///< The sampled rotation and translation. Kinoko sets it to the identity
};

/// @brief A handle to a `CHR0` animation, which moves, rotates and scales a model's nodes
/// @details Each node has a track for each component it animates. A track is either a constant
/// value or a list of keyframes, which are interpolated with a cubic Hermite spline.
class ResAnmChr {
public:
    /// @brief A keyframe stored in 6 bytes
    /// @details This is more compact than @ref Frm96Data, but less precise: frames are in steps of
    /// 1/32, and values are in steps of @ref FVS48Data::scale.
    struct Frm48Data {
        s16 frame; ///< The keyframe's frame, in fixed point with 5 fractional bits
        u16 value; ///< The keyframe's value, as a number of steps above @ref FVS48Data::offset
        s16 slope; ///< The value's rate of change per frame, in fixed point with 8 fractional bits
    };

    /// @brief A track's keyframes, each stored in 6 bytes
    struct FVS48Data {
        f32 scale;                ///< The size of one step of @ref Frm48Data::value
        f32 offset;               ///< The value of a keyframe whose @ref Frm48Data::value is 0
        Frm48Data frameValues[1]; ///< The keyframes, sorted by frame
    };

    /// @brief A keyframe stored in 12 bytes
    struct Frm96Data {
        f32 frame; ///< The keyframe's frame
        f32 value; ///< The keyframe's value
        f32 slope; ///< The value's rate of change per frame
    };

    /// @brief A track's keyframes, each stored in 12 bytes
    struct FVS96Data {
        Frm96Data frameValues[1]; ///< The keyframes, sorted by frame
    };

    /// @brief A track's keyframes, in one of the keyframe formats
    /// @details The node's @ref NodeData::Flag values give the format.
    struct FVSData {
        u16 numFrameValues;        ///< The number of keyframes
        u8 PADDING_0x2[0x4 - 0x2]; ///< Padding
        f32 invKeyFrameRange;      ///< 1 / (the last keyframe's frame - the first keyframe's frame)

        union {
            FVS48Data fvs48; ///< The keyframes, if each is stored in 6 bytes
            FVS96Data fvs96; ///< The keyframes, if each is stored in 12 bytes
        };
    };

    /// @brief A track with one 4-byte value per frame
    struct CV32Data {
        f32 values[1]; ///< The value on each frame
    };

    /// @brief A track with one value per frame. Kinoko never reads it
    struct CVData {
        CV32Data cv32; ///< The values, if each is stored in 4 bytes
    };

    /// @brief A track that isn't constant: either keyframes or one value per frame
    struct AnmData {
        union {
            FVSData fvs; ///< The track's keyframes
            CVData cv;   ///< The track's value on each frame
        };
    };

    /// @brief The animation of one node
    struct NodeData {
        /// @brief Describes the node's transform and how each of its tracks is stored
        /// @details The scale, rotation and translation each have a format, selected by their
        /// `FMT` bits. Kinoko only reads `FLAG_SCALE_UNIFORM`, the `FLAG_SCALE_*_CONST` flags,
        /// `FLAG_SCALE_FMT_MASK` and `FLAG_HAS_SRT_MASK`.
        enum Flag {
            FLAG_ANM_EXISTS = (1 << 0),
            FLAG_MTX_IDENT = (1 << 1),
            FLAG_ROT_TRANS_ZERO = (1 << 2),
            FLAG_SCALE_ONE = (1 << 3),
            FLAG_SCALE_UNIFORM = (1 << 4),
            FLAG_ROT_ZERO = (1 << 5),
            FLAG_TRANS_ZERO = (1 << 6),
            FLAG_PATCH_SCALE = (1 << 7),
            FLAG_PATCH_ROT = (1 << 8),
            FLAG_PATCH_TRANS = (1 << 9),

            // Maya Scale Compensation
            FLAG_SSC_APPLY = (1 << 10),
            FLAG_SSC_PARENT = (1 << 11),

            // Softimage Hierarchical Scaling
            FLAG_XSI_SCALING = (1 << 12),

            FLAG_SCALE_X_CONST = (1 << 13),
            FLAG_SCALE_Y_CONST = (1 << 14),
            FLAG_SCALE_Z_CONST = (1 << 15),

            FLAG_ROT_X_CONST = (1 << 16),
            FLAG_ROT_Y_CONST = (1 << 17),
            FLAG_ROT_Z_CONST = (1 << 18),

            FLAG_TRANS_X_CONST = (1 << 19),
            FLAG_TRANS_Y_CONST = (1 << 20),
            FLAG_TRANS_Z_CONST = (1 << 21),

            FLAG_HAS_SCALE = (1 << 22),
            FLAG_HAS_ROT = (1 << 23),
            FLAG_HAS_TRANS = (1 << 24),

            FLAG_SCALE_FVS32_FMT = (1 << 25),
            FLAG_SCALE_FVS48_FMT = (1 << 26),
            FLAG_SCALE_FVS96_FMT = FLAG_SCALE_FVS32_FMT | FLAG_SCALE_FVS48_FMT,

            FLAG_ROT_FVS32_FMT = (1 << 27),
            FLAG_ROT_FVS48_FMT = (1 << 28),
            FLAG_ROT_FVS96_FMT = FLAG_ROT_FVS32_FMT | FLAG_ROT_FVS48_FMT,

            FLAG_ROT_CV8_FMT = (1 << 29),
            FLAG_ROT_CV16_FMT = (1 << 27) | (1 << 29),
            FLAG_ROT_CV32_FMT = (1 << 28) | (1 << 29),

            FLAG_TRANS_FVS32_FMT = (1 << 30),
            FLAG_TRANS_FVS48_FMT = (1 << 31),
            FLAG_TRANS_FVS96_FMT = FLAG_TRANS_FVS32_FMT | FLAG_TRANS_FVS48_FMT,

            FLAG_HAS_SRT_MASK = FLAG_HAS_SCALE | FLAG_HAS_ROT | FLAG_HAS_TRANS,

            FLAG_SCALE_FMT_MASK = FLAG_SCALE_FVS32_FMT | FLAG_SCALE_FVS48_FMT |
                    FLAG_SCALE_FVS96_FMT,

            FLAG_ROT_FMT_MASK = FLAG_ROT_FVS32_FMT | FLAG_ROT_FVS48_FMT | FLAG_ROT_FVS96_FMT |
                    FLAG_ROT_CV8_FMT | FLAG_ROT_CV16_FMT | FLAG_ROT_CV32_FMT,

            FLAG_TRANS_FMT_MASK = FLAG_TRANS_FVS32_FMT | FLAG_TRANS_FVS48_FMT | FLAG_TRANS_FVS96_FMT
        };

        /// @brief One track of the node
        /// @details If the component's `CONST` flag is set, the track is a constant value.
        /// Otherwise, it's an offset to the track's @ref ResAnmChr::AnmData.
        union AnmData {
            s32 toResAnmChrAnmData; ///< The offset from this node to the track's data
            f32 constValue;         ///< The track's value on every frame
        };

        s32 name;        ///< The offset from this node to its name
        u32 flags;       ///< The node's @ref Flag values
        AnmData anms[1]; ///< The node's tracks, in the order scale, rotation, translation
    };

    STATIC_ASSERT(sizeof(NodeData) == 0xC);

    /// @brief The animation's length and play policy
    struct InfoData {
        /// @brief Reads the info from a stream
        /// @param stream The stream, positioned at the info
        void read(EGG::Stream &stream) {
            numFrame = stream.read_u16();
            numNode = stream.read_u16();
            policy = static_cast<AnmPolicy>(stream.read_u32());
            scalingRule = stream.read_u32();
        }

        u16 numFrame;     ///< The number of frames in the animation
        u16 numNode;      ///< The number of nodes the animation moves
        AnmPolicy policy; ///< What the animation does after its last frame
        u32 scalingRule;  ///< How scale is passed down the node hierarchy. Unused in Kinoko
    };

    STATIC_ASSERT(sizeof(InfoData) == 0xC);

    /// @brief The `CHR0` block in memory
    struct Data {
        ResBlockHeaderData header; ///< The block's header
        u32 revision;              ///< The version of the `CHR0` format
        s32 toResFileData;         ///< The offset from this block to the start of the `.brres` file
        s32 toChrDataDic;          ///< The offset from this block to the dictionary of nodes
        s32 toResUserData;         ///< The offset from this block to its user data
        s32 name;                  ///< The offset from this block to the animation's name
        s32 originalPath;          ///< The offset from this block to the animation's source path
        InfoData info;             ///< The animation's length and play policy
    };

    STATIC_ASSERT(sizeof(Data) == 0x2C);

    /// @brief Constructor
    /// @param data The `CHR0` block in memory
    /// @details Reads the animation's info into @ref m_infoData.
    ResAnmChr(const void *data) : m_rawData(reinterpret_cast<const Data *>(data)) {
        EGG::RamStream stream = EGG::RamStream(data, sizeof(Data));
        read(stream);
    }

    /// @brief Destructor
    ~ResAnmChr() = default;

    /// @brief Reads the animation's info into @ref m_infoData
    /// @param stream A stream over the `CHR0` block
    void read(EGG::Stream &stream) {
        stream.jump(offsetof(Data, info));
        m_infoData.read(stream);
    }

    [[nodiscard]] ChrAnmResult getAnmResult(f32 frame, size_t idx) const;

    /// @beginGetters

    /// @brief Gets the number of frames in the animation
    /// @return The number of frames
    [[nodiscard]] u16 frameCount() const {
        return m_infoData.numFrame;
    }

    /// @brief Gets what the animation does after its last frame
    /// @return The play policy
    [[nodiscard]] AnmPolicy policy() const {
        return m_infoData.policy;
    }

    /// @endGetters

private:
    /// @brief A function that samples a node, for one combination of scale, rotation and
    /// translation tracks
    /// @param frame The frame to sample
    /// @param result The result to fill in
    /// @param infoData The animation's info
    /// @param nodeData The node to sample
    typedef void (*GetAnmResultFunc)(f32 frame, ChrAnmResult &result,
            const ResAnmChr::InfoData &infoData, const ResAnmChr::NodeData *nodeData);

    const Data *m_rawData; ///< The `CHR0` block in memory
    InfoData m_infoData;   ///< The animation's info, read from the block

    /// @brief The number of combinations of scale, rotation and translation tracks
    static constexpr size_t NUM_RESULT_FUNCS = 8;

    /// @brief The sampling function for each combination of tracks, indexed by the node's
    /// `NodeData::FLAG_HAS_SRT_MASK` bits
    static const std::array<GetAnmResultFunc, NUM_RESULT_FUNCS> s_getAnmResultTable;
};

/// @brief A `CHR0` animation paired with a @ref FrameCtrl to play it
class AnmObjChrRes : public FrameCtrl {
public:
    /// @brief Constructor
    /// @param chr The animation
    /// @details Plays from frame 0 to the animation's last frame, with the animation's play policy.
    AnmObjChrRes(const ResAnmChr &chr)
        : FrameCtrl(0.0f, chr.frameCount(), GetAnmPlayPolicy(chr.policy())), m_resAnmChr(chr) {}

    /// @brief Destructor
    ~AnmObjChrRes() = default;

    /// @beginGetters

    /// @brief Gets the number of frames in the animation
    /// @return The number of frames
    [[nodiscard]] u16 frameCount() const {
        return m_resAnmChr.frameCount();
    }

    /// @endGetters

private:
    const ResAnmChr m_resAnmChr; ///< The animation
};

} // namespace Kinoko::Abstract::g3d

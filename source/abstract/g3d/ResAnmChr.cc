#include "ResAnmChr.hh"

#include "abstract/g3d/ResDic.hh"

// Credit: kiwi515/ogws

namespace Kinoko::Abstract::g3d {

/// @addr{0x80055540}
/// @brief Samples one node of the animation
/// @param frame The frame to sample
/// @param idx The index of the node in the animation's dictionary of nodes
/// @return The node's transform on `frame`
/// @details Copies the node's transform flags into the result, then calls the sampling function
/// for the node's combination of scale, rotation and translation tracks.
/// @warning Kinoko only implements nodes that have a scale track and nothing else. For any other
/// node, only @ref ChrAnmResult::flags is set.
ChrAnmResult ResAnmChr::getAnmResult(f32 frame, size_t idx) const {
    s32 offset = parse<s32>(m_rawData->toChrDataDic);
    ResDic dic = ResDic(reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(m_rawData) + offset));
    const NodeData *data = reinterpret_cast<const NodeData *>(dic[idx]);

    u32 flags = parse<u32>(data->flags);

    ChrAnmResult result;
    result.flags = flags &
            (ChrAnmResult::Flag::FLAG_ANM_EXISTS | ChrAnmResult::Flag::FLAG_MTX_IDENT |
                    ChrAnmResult::Flag::FLAG_ROT_TRANS_ZERO | ChrAnmResult::Flag::FLAG_SCALE_ONE |
                    ChrAnmResult::Flag::FLAG_SCALE_UNIFORM | ChrAnmResult::Flag::FLAG_ROT_ZERO |
                    ChrAnmResult::Flag::FLAG_TRANS_ZERO | ChrAnmResult::Flag::FLAG_PATCH_SCALE |
                    ChrAnmResult::Flag::FLAG_PATCH_ROT | ChrAnmResult::Flag::FLAG_PATCH_TRANS |
                    ChrAnmResult::Flag::FLAG_SSC_APPLY | ChrAnmResult::Flag::FLAG_SSC_PARENT |
                    ChrAnmResult::Flag::FLAG_XSI_SCALING);

    u32 index = (flags & NodeData::Flag::FLAG_HAS_SRT_MASK) >> 22;

    ASSERT(index < s_getAnmResultTable.size());

    (*s_getAnmResultTable[index])(frame, result, m_infoData, data);

    return result;
}

/// @brief An iterator over a track's keyframes
/// @tparam TData The keyframe type, @ref ResAnmChr::Frm48Data or @ref ResAnmChr::Frm96Data
/// @tparam TDerived The derived iterator type, which @ref operator+() returns
template <typename TData, typename TDerived>
class CResAnmChrFrmBase {
public:
    /// @brief Constructor
    /// @param ptr The keyframe to start at
    CResAnmChrFrmBase(const TData *ptr) : m_ptr(ptr) {}

    /// @brief Moves to the next keyframe
    void operator++(int) {
        m_ptr++;
    }

    /// @brief Moves to the previous keyframe
    void operator--(int) {
        m_ptr--;
    }

    /// @brief Gets an iterator to a later keyframe
    /// @param n The number of keyframes to move forward
    /// @return An iterator to the keyframe `n` after this one
    [[nodiscard]] TDerived operator+(int n) const {
        return TDerived(m_ptr + n);
    }

protected:
    const TData *m_ptr; ///< The current keyframe
};

/// @brief An iterator over a track's keyframes, specialized for each keyframe type
/// @tparam T The keyframe type
template <typename T>
class CResAnmChrFrm;

/// @brief An iterator over a track's 6-byte keyframes
template <>
class CResAnmChrFrm<ResAnmChr::Frm48Data>
    : public CResAnmChrFrmBase<ResAnmChr::Frm48Data, CResAnmChrFrm<ResAnmChr::Frm48Data>> {
public:
    /// @brief Constructor
    /// @param ptr The keyframe to start at
    CResAnmChrFrm(const ResAnmChr::Frm48Data *ptr) : CResAnmChrFrmBase(ptr) {}

    /// @brief Gets the keyframe's frame, in fixed point
    /// @return The frame, in steps of 1/32
    [[nodiscard]] s16 GetFrame() const {
        return parse<s16>(m_ptr->frame);
    }

    /// @brief Gets the keyframe's frame
    /// @return The frame
    [[nodiscard]] f32 GetFrameF32() const {
        return static_cast<f32>(GetFrame()) * (1.0f / 32.0f);
    }

    /// @brief Gets the keyframe's value
    /// @param pFVSData The track the keyframe belongs to
    /// @return The track's @ref ResAnmChr::FVS48Data::scale times the keyframe's value, plus the
    /// track's @ref ResAnmChr::FVS48Data::offset
    [[nodiscard]] f32 GetValue(const ResAnmChr::FVSData *pFVSData) const {
        f32 x = parse<f32>(pFVSData->fvs48.scale);
        f32 y = static_cast<f32>(parse<u16>(m_ptr->value));
        f32 z = parse<f32>(pFVSData->fvs48.offset);

        return EGG::Mathf::fma(x, y, z);
    }

    /// @brief Gets the value's rate of change per frame at the keyframe
    /// @return The slope
    [[nodiscard]] f32 GetSlope() const {
        return static_cast<f32>(parse<s16>(m_ptr->slope)) * (1.0f / 256.0f);
    }
};

/// @brief An iterator over a track's 12-byte keyframes
template <>
class CResAnmChrFrm<ResAnmChr::Frm96Data>
    : public CResAnmChrFrmBase<ResAnmChr::Frm96Data, CResAnmChrFrm<ResAnmChr::Frm96Data>> {
public:
    /// @brief Constructor
    /// @param ptr The keyframe to start at
    CResAnmChrFrm(const ResAnmChr::Frm96Data *ptr) : CResAnmChrFrmBase(ptr) {}

    /// @brief Gets the keyframe's frame
    /// @return The frame
    [[nodiscard]] f32 GetFrame() const {
        return parse<f32>(m_ptr->frame);
    }

    /// @brief Gets the keyframe's frame
    /// @return The frame, the same as @ref GetFrame()
    [[nodiscard]] f32 GetFrameF32() const {
        return parse<f32>(m_ptr->frame);
    }

    /// @brief Gets the keyframe's value
    /// @return The value
    [[nodiscard]] f32 GetValue(const ResAnmChr::FVSData * /*pFVSData*/) const {
        return parse<f32>(m_ptr->value);
    }

    /// @brief Gets the value's rate of change per frame at the keyframe
    /// @return The slope
    [[nodiscard]] f32 GetSlope() const {
        return parse<f32>(m_ptr->slope);
    }
};

/// @brief The keyframe type and helpers for one track format, specialized for each format
/// @tparam T The track format, @ref ResAnmChr::FVS48Data or @ref ResAnmChr::FVS96Data
template <typename T>
class CAnmFmtTraits;

/// @brief The keyframe type and helpers for tracks of 6-byte keyframes
template <>
class CAnmFmtTraits<ResAnmChr::FVS48Data> {
public:
    typedef ResAnmChr::Frm48Data TFrmData; ///< The keyframe type
    typedef s16 TFrame;                    ///< The type of a keyframe's frame

    /// @brief Gets an iterator to one of a track's keyframes
    /// @param pFVSData The track
    /// @param index The index of the keyframe
    /// @return An iterator to the keyframe
    [[nodiscard]] static CResAnmChrFrm<TFrmData> GetKeyFrame(const ResAnmChr::FVSData *pFVSData,
            int index) {
        return CResAnmChrFrm<TFrmData>(&pFVSData->fvs48.frameValues[index]);
    }

    /// @brief Converts a frame to the keyframes' fixed point
    /// @param frame The frame
    /// @return The frame, in steps of 1/32
    [[nodiscard]] static TFrame QuantizeFrame(f32 frame) {
        return static_cast<TFrame>(frame * 32.0f);
    }
};

/// @brief The keyframe type and helpers for tracks of 12-byte keyframes
template <>
class CAnmFmtTraits<ResAnmChr::FVS96Data> {
public:
    typedef ResAnmChr::Frm96Data TFrmData; ///< The keyframe type
    typedef f32 TFrame;                    ///< The type of a keyframe's frame

    /// @brief Gets an iterator to one of a track's keyframes
    /// @param pFVSData The track
    /// @param index The index of the keyframe
    /// @return An iterator to the keyframe
    [[nodiscard]] static CResAnmChrFrm<TFrmData> GetKeyFrame(const ResAnmChr::FVSData *pFVSData,
            int index) {
        return CResAnmChrFrm<TFrmData>(&pFVSData->fvs96.frameValues[index]);
    }

    /// @brief Converts a frame to the keyframes' frame type
    /// @param frame The frame
    /// @return `frame`, unchanged
    [[nodiscard]] static TFrame QuantizeFrame(f32 frame) {
        return frame;
    }
};

/// @brief Samples a track of keyframes
/// @tparam TTraits The @ref CAnmFmtTraits for the track's format
/// @param frame The frame to sample
/// @param pFVSData The track
/// @return The track's value on `frame`
/// @details Before the first keyframe or after the last, returns that keyframe's value. Otherwise,
/// guesses which keyframe comes just before `frame` by assuming the keyframes are evenly spaced,
/// then steps from that guess to the right one. The value is then interpolated between that
/// keyframe and the next with a cubic Hermite spline.
template <typename TTraits>
[[nodiscard]] f32 CalcAnimationFVS(f32 frame, const ResAnmChr::FVSData *pFVSData) {
    auto first = TTraits::GetKeyFrame(pFVSData, 0);
    auto last = TTraits::GetKeyFrame(pFVSData, parse<u16>(pFVSData->numFrameValues) - 1);

    if (frame <= first.GetFrameF32()) {
        return first.GetValue(pFVSData);
    }

    if (last.GetFrameF32() <= frame) {
        return last.GetValue(pFVSData);
    }

    f32 frameOffset = frame - first.GetFrameF32();
    f32 numKeyFrame = static_cast<f32>(parse<u16>(pFVSData->numFrameValues));

    f32 f_estimatePos = parse<f32>(pFVSData->invKeyFrameRange) * (frameOffset * numKeyFrame);
    u16 i_estimatePos = static_cast<u16>(f_estimatePos);

    auto left = TTraits::GetKeyFrame(pFVSData, i_estimatePos);
    auto quantized = TTraits::QuantizeFrame(frame);

    if (quantized < left.GetFrame()) {
        do {
            left--;
        } while (quantized < left.GetFrame());
    } else {
        do {
            left++;
        } while (left.GetFrame() <= quantized);

        left--;
    }

    if (frame == left.GetFrameF32()) {
        return left.GetValue(pFVSData);
    }

    auto right = left + 1;

    f32 v0 = left.GetValue(pFVSData);
    f32 t0 = left.GetSlope();
    f32 v1 = right.GetValue(pFVSData);
    f32 t1 = right.GetSlope();

    f32 f0 = left.GetFrameF32();
    f32 f1 = right.GetFrameF32();

    f32 frameDelta = frame - f0;
    f32 keyFrameDelta = f1 - f0;
    f32 keyFrameDeltaInv = EGG::Mathf::finv(keyFrameDelta);
    f32 t = frameDelta * keyFrameDeltaInv;
    f32 tMinus1 = EGG::Mathf::fms(frameDelta, keyFrameDeltaInv, 1.0f);
    f32 tanInterp = EGG::Mathf::fma(tMinus1, t0, t * t1);
    f32 scaledCurve = t * (EGG::Mathf::fms(2.0f, t, 3.0f) * (v0 - v1));

    return EGG::Mathf::fma(frameDelta * tMinus1, tanInterp, EGG::Mathf::fma(t, scaledCurve, v0));
}

/// @brief Samples one track of a node
/// @tparam T The track's format, @ref ResAnmChr::FVS48Data or @ref ResAnmChr::FVS96Data
/// @param frame The frame to sample
/// @param nodeData The node
/// @param anmData The track
/// @param constant Whether the track is a constant value
/// @return The track's value on `frame`
template <typename T>
[[nodiscard]] f32 CalcResultFVS(f32 frame, const ResAnmChr::NodeData *nodeData,
        const ResAnmChr::NodeData::AnmData *anmData, bool constant) {
    if (constant) {
        return parse<f32>(anmData->constValue);
    }

    const ResAnmChr::AnmData *pFVSAnmData = reinterpret_cast<const ResAnmChr::AnmData *>(
            reinterpret_cast<uintptr_t>(nodeData) + parse<s32>(anmData->toResAnmChrAnmData));

    return CalcAnimationFVS<CAnmFmtTraits<T>>(frame, &pFVSAnmData->fvs);
}

/// @brief Samples one track of a node, whose keyframes are stored in 6 bytes
/// @param frame The frame to sample
/// @param nodeData The node
/// @param anmData The track
/// @param constant Whether the track is a constant value
/// @return The track's value on `frame`
[[nodiscard]] inline f32 CalcResult48(f32 frame, const ResAnmChr::NodeData *nodeData,
        const ResAnmChr::NodeData::AnmData *anmData, bool constant) {
    return CalcResultFVS<ResAnmChr::FVS48Data>(frame, nodeData, anmData, constant);
}

/// @brief Samples one track of a node, whose keyframes are stored in 12 bytes
/// @param frame The frame to sample
/// @param nodeData The node
/// @param anmData The track
/// @param constant Whether the track is a constant value
/// @return The track's value on `frame`
[[nodiscard]] inline f32 CalcResult96(f32 frame, const ResAnmChr::NodeData *nodeData,
        const ResAnmChr::NodeData::AnmData *anmData, bool constant) {
    return CalcResultFVS<ResAnmChr::FVS96Data>(frame, nodeData, anmData, constant);
}

/// @brief Samples a node's scale
/// @param frame The frame to sample
/// @param result The sampled scale
/// @param nodeData The node
/// @param anmData The node's first scale track
/// @return The node's track after its scale tracks
/// @details A uniform scale has one track, used for all three components. Otherwise, there is one
/// track per component. If the scale's format is unknown, `result` is set to zero.
static const ResAnmChr::NodeData::AnmData *GetAnmScale(f32 frame, EGG::Vector3f &result,
        const ResAnmChr::NodeData *nodeData, const ResAnmChr::NodeData::AnmData *anmData) {
    u32 flags = parse<u32>(nodeData->flags);

    switch (flags & ResAnmChr::NodeData::Flag::FLAG_SCALE_FMT_MASK) {
    case 0:
    case ResAnmChr::NodeData::Flag::FLAG_SCALE_FVS32_FMT:
    case ResAnmChr::NodeData::Flag::FLAG_SCALE_FVS48_FMT: {
        result.x = CalcResult48(frame, nodeData, anmData++,
                flags & ResAnmChr::NodeData::FLAG_SCALE_X_CONST);

        if (flags & ResAnmChr::NodeData::FLAG_SCALE_UNIFORM) {
            result.y = result.x;
            result.z = result.x;
        } else {
            result.y = CalcResult48(frame, nodeData, anmData++,
                    flags & ResAnmChr::NodeData::Flag::FLAG_SCALE_Y_CONST);
            result.z = CalcResult48(frame, nodeData, anmData++,
                    flags & ResAnmChr::NodeData::Flag::FLAG_SCALE_Z_CONST);
        }
    } break;
    case ResAnmChr::NodeData::Flag::FLAG_SCALE_FVS96_FMT: {
        result.x = CalcResult96(frame, nodeData, anmData++,
                flags & ResAnmChr::NodeData::FLAG_SCALE_X_CONST);

        if (flags & ResAnmChr::NodeData::FLAG_SCALE_UNIFORM) {
            result.y = result.x;
            result.z = result.x;
        } else {
            result.y = CalcResult96(frame, nodeData, anmData++,
                    flags & ResAnmChr::NodeData::FLAG_SCALE_Y_CONST);
            result.z = CalcResult96(frame, nodeData, anmData++,
                    flags & ResAnmChr::NodeData::FLAG_SCALE_Z_CONST);
        }
    } break;
    default: {
        result.setZero();
    }
    }

    return anmData;
}

/// @brief The sampling function for combinations of tracks that Kinoko doesn't implement
/// @details Leaves the result unchanged.
static void GetAnmResult_Stub(f32 /*frame*/, ChrAnmResult & /*result*/,
        const ResAnmChr::InfoData & /*infoData*/, const ResAnmChr::NodeData * /*nodeData*/) {}

/// @brief The sampling function for a node with a scale track and nothing else
/// @param frame The frame to sample
/// @param result The result, whose @ref ChrAnmResult::s and @ref ChrAnmResult::rt are set
/// @param nodeData The node
/// @details Sets the rotation and translation to the identity.
static void GetAnmResult_S(f32 frame, ChrAnmResult &result,
        const ResAnmChr::InfoData & /*infoData*/, const ResAnmChr::NodeData *nodeData) {
    GetAnmScale(frame, result.s, nodeData, nodeData->anms);
    result.rt = EGG::Matrix34f::ident;
}

const std::array<ResAnmChr::GetAnmResultFunc, ResAnmChr::NUM_RESULT_FUNCS>
        ResAnmChr::s_getAnmResultTable = {{
                &GetAnmResult_Stub,
                &GetAnmResult_S,
                &GetAnmResult_Stub,
                &GetAnmResult_Stub,
                &GetAnmResult_Stub,
                &GetAnmResult_Stub,
                &GetAnmResult_Stub,
                &GetAnmResult_Stub,
        }};

} // namespace Kinoko::Abstract::g3d

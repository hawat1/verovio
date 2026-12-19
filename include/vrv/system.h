/////////////////////////////////////////////////////////////////////////////
// Name:        system.h
// Author:      Laurent Pugin
// Created:     2011
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-18: follow changes to MusicXML instrument names at system starts.
// Modified for Folio, 2026-12: the system and staff distances set for one system (GetEncodedSystemDistance etc.).
// Modified for Folio, 2026-12: the horizontal justification applied to the system (GetDrawingJustificationRatio).
// Modified for Folio, 2026-12: the estimated justification ratio applied to the system (GetDrawingEstimate).
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_SYSTEM_H__
#define __VRV_SYSTEM_H__

#include <map>

#include "drawinginterface.h"
#include "editorial.h"
#include "object.h"
#include "verticalaligner.h"
#include "vrvdef.h"

namespace vrv {

class SystemMilestoneEnd;
class DeviceContext;
class Ending;
class Measure;
class ScoreDef;
class Slur;
class Staff;

//----------------------------------------------------------------------------
// System
//----------------------------------------------------------------------------

/**
 * This class represents a system in a laid-out score (Doc).
 * A System is contained in a Page.
 * It contains Staff objects.
 */
class System : public Object, public DrawingListInterface, public AttTyped {
public:
    /**
     * @name Constructors, destructors, and other standard methods
     * Reset method resets all attribute classes
     */
    ///@{
    System();
    virtual ~System();
    void Reset() override;
    std::string GetClassName() const override { return "system"; }
    ///@}

    /**
     * @name Methods for adding allowed content
     */
    ///@{
    bool IsSupportedChild(ClassId classId) override;
    ///@}

    /**
     * @name Get the X and Y drawing position
     */
    ///@{
    int GetDrawingX() const override;
    int GetDrawingY() const override;
    ///@}

    /**
     * @name Get and set the X and Y drawing relative positions
     */
    ///@{
    int GetDrawingXRel() const { return m_drawingXRel; }
    virtual void SetDrawingXRel(int drawingXRel);
    int GetDrawingYRel() const { return m_drawingYRel; }
    virtual void SetDrawingYRel(int drawingYRel);
    ///@}

    /**
     * @name Set and get the labels drawing width (normal and abbreviated)
     */
    ///@{
    int GetDrawingLabelsWidth() const;
    void SetDrawingLabelsWidth(int width);
    int GetDrawingAbbrLabelsWidth() const { return m_drawingAbbrLabelsWidth; }
    void SetDrawingAbbrLabelsWidth(int width);
    struct LabelMetrics {
        int staffSize;
        int space;
        int width;
    };
    using LabelWidths = std::map<std::string, LabelMetrics>;
    const LabelWidths &GetLabelWidths() const { return m_labelWidths; }
    void RecordLabel(const Object *owner, int staffSize, int space, int width)
    {
        m_labelWidths[owner->GetID()] = { staffSize, space, width };
    }
    void ResetDrawingAbbrLabelsWidth()
    {
        m_drawingAbbrLabelsWidth = 0;
        m_labelWidths.clear();
    }
    ///@}

    /**
     * Return the height of the system
     */
    int GetHeight() const;

    /**
     * Return the top (first) visible staff in the measure (if any).
     * Takes into account system optimization
     */
    ///@{
    Staff *GetTopVisibleStaff(bool includeOssia);
    const Staff *GetTopVisibleStaff(bool includeOssia) const;
    ///@}

    /**
     * Return the minimus system spacing
     */
    int GetMinimumSystemSpacing(const Doc *doc) const;

    /**
     * @name Distances set for this system (Folio)
     * A scoreDef among the system's children (in the music, just before one of its measures) can set distances for
     * this system alone (MusicXML <print> system-distance and staff-distance): @spacing.system, from the previous
     * system's bottom line to this system's top line, and staffDef@spacing, from the bottom line of the staff above
     * staff n to its top line. The first scoreDef that sets each one wins, and none is carried to later systems.
     * GetSystemDistance falls back to the score-wide scoreDef@spacing.system of the system's drawing scoreDef, unless
     * the spacingSystem option is set. HasOwnSystemDistance is true when this system's own distance places it (it is
     * not the first system of its page). Distances are in drawing units, VRV_UNSET when none is set.
     */
    ///@{
    int GetEncodedSystemDistance(const Doc *doc) const;
    int GetSystemDistance(const Doc *doc) const;
    bool HasOwnSystemDistance(const Doc *doc) const;
    int GetEncodedStaffDistance(const Doc *doc, int staffN) const;
    ///@}

    /**
     * @name The horizontal justification applied to the system (Folio)
     * The ratio by which JustifyXFunctor scaled the system's justifiable widths, and whether it scaled them: 1 and
     * false when it did not (noJustification, adjustPageWidth, or a last system minLastJustification leaves as it is).
     * AlignMeasuresFunctor, which every horizontal layout runs before justification, resets them. Written to the SVG
     * with the svgLayoutData option.
     */
    ///@{
    void SetDrawingJustification(double ratio, bool justified);
    void ResetDrawingJustification() { this->SetDrawingJustification(1.0, false); }
    double GetDrawingJustificationRatio() const { return m_drawingJustificationRatio; }
    bool IsDrawingJustified() const { return m_drawingJustified; }
    ///@}

    /**
     * @name The estimated justification ratio applied to the system's duration spaces (Folio)
     * The ratio CalcAlignmentXPosFunctor multiplied the system's duration spaces by (1 when it applied none); the
     * room it was estimated from (GetEstimateRoom, VRV_UNSET when the system had no cast-off widths); and, for a
     * system that is last of its mdiv or selection, the value carried into it from the system before, which the
     * ratio may not exceed. Recorded on every horizontal layout of a page, reset with the system. Written to the SVG
     * with the svgLayoutData option.
     */
    ///@{
    void SetDrawingEstimate(double estimate, int room);
    void SetDrawingEstimateLimit(double limit);
    void ResetDrawingEstimate();
    double GetDrawingEstimate() const { return m_drawingEstimate; }
    bool HasDrawingEstimateRoom() const { return (m_drawingEstimateRoom != VRV_UNSET); }
    int GetDrawingEstimateRoom() const { return m_drawingEstimateRoom; }
    bool HasDrawingEstimateLimit() const { return m_drawingHasEstimateLimit; }
    double GetDrawingEstimateLimit() const { return m_drawingEstimateLimit; }
    ///@}

    /**
     * Return the index position of the system in its page parent
     */
    int GetSystemIdx() const { return Object::GetIdx(); }

    bool SetCurrentFloatingPositioner(
        int staffN, FloatingObject *object, Object *objectX, Object *objectY, char spanningType = SPANNING_START_END);

    /**
     * @name Setter and getter of the drawing scoreDef
     */
    ///@{
    ScoreDef *GetDrawingScoreDef() { return m_drawingScoreDef; }
    const ScoreDef *GetDrawingScoreDef() const { return m_drawingScoreDef; }
    void SetDrawingScoreDef(ScoreDef *drawingScoreDef);
    void ResetDrawingScoreDef();
    ///@}

    /**
     * Check if the notes between the start and end have mixed drawing stem directions.
     * The start and end element are expected to be on the same staff and same layer.
     */
    bool HasMixedDrawingStemDir(const LayerElement *start, const LayerElement *end) const;

    /**
     * Get preferred curve direction based on the starting and ending point of the slur
     */
    curvature_CURVEDIR GetPreferredCurveDirection(
        const LayerElement *start, const LayerElement *end, const Slur *slur) const;

    /**
     * @name Setter and getter of the drawing visible flag
     */
    ///@{
    bool IsDrawingOptimized() const { return m_drawingIsOptimized; }
    void IsDrawingOptimized(bool drawingIsOptimized) { m_drawingIsOptimized = drawingIsOptimized; }
    ///@}

    /**
     * Add an object to the drawing list but only if necessary.
     * Check types but also links (dynam, dir) and extensions (trill).
     */
    void AddToDrawingListIfNecessary(Object *object);

    /**
     * @name Check if the system is the first or last in page or of a selection or of an mdiv by looking at the next
     * sibling
     */
    ///@{
    bool IsFirstInPage() const;
    bool IsLastInPage() const;
    bool IsFirstOfMdiv() const;
    bool IsLastOfMdiv() const;
    bool IsFirstOfSelection() const;
    bool IsLastOfSelection() const;
    ///@}

    /**
     * Estimate the justification ratio from the castoff system widths and the desired page width
     */
    double EstimateJustificationRatio(const Doc *doc) const;

    /**
     * @name Folio: whether the system has the cast-off widths EstimateJustificationRatio estimates from, and the
     * room it divides by the cast-off justifiable width (the same expression)
     */
    ///@{
    bool HasCastOffWidths() const;
    int GetEstimateRoom(const Doc *doc) const;
    ///@}

    /**
     * Reverse of ConvertToCastOffMensural()
     */
    void ConvertToUnCastOffMensuralSystem();

    //----------//
    // Functors //
    //----------//

    /**
     * Interface for class functor visitation
     */
    ///@{
    FunctorCode Accept(Functor &functor) override;
    FunctorCode Accept(ConstFunctor &functor) const override;
    FunctorCode AcceptEnd(Functor &functor) override;
    FunctorCode AcceptEnd(ConstFunctor &functor) const override;
    ///@}

public:
    SystemAligner m_systemAligner;

public:
    /** System left margin (MEI scoredef@system.leftmar). Saved if != 0 */
    int m_systemLeftMar;
    /** System right margin (MEI scoredef@system.rightmar). Saved if != 0 */
    int m_systemRightMar;
    /**
     * The Y absolute position of the staff for facsimile (transcription) encodings.
     * This is the top left corner of the system.
     */
    int m_drawingFacsY;
    /**
     * The x absolute position of the  system for facsimile layouts.
     * This is the top left corner of the system.
     */
    int m_drawingFacsX;
    /**
     * The width used by the abbreviated labels at the left of the system.
     * It is used internally when calculating the layout and it is not stored in the file.
     */
    int m_drawingAbbrLabelsWidth;
    LabelWidths m_labelWidths;
    /**
     * @name The total width of the system.
     * It is computed during the layout processed and used for calculating the justification ratio.
     */
    ///@{
    int m_drawingTotalWidth;
    int m_drawingJustifiableWidth;
    ///@}
    /**
     * @name The cast off width of the system.
     * It is computed during castoff and used for adjusting the horizontal spacing for a given duration.
     * This technique prevents large justification ratios and improves the horizontal layout.
     */
    ///@{
    int m_castOffTotalWidth;
    int m_castOffJustifiableWidth;
    ///@}

protected:
    /**
     * The X relative position of the system.
     * It is used internally when calculating the layout and it is not stored in the file.
     */
    int m_drawingXRel;
    /**
     * The Y relative position of the system.
     * It is used internally when calculating the layout and it is not stored in the file.
     */
    int m_drawingYRel;

private:
    /**
     * The drawing scoreDef at the beginning of the system.
     */
    ScoreDef *m_drawingScoreDef;

    /**
     * A flag indicating if the system is optimized.
     * This does not mean that a staff is hidden, but only that it can be optimized.
     */
    bool m_drawingIsOptimized;

    /**
     * @name Folio: the horizontal justification applied to the system
     */
    ///@{
    double m_drawingJustificationRatio;
    bool m_drawingJustified;
    ///@}

    /**
     * @name Folio: the estimated justification ratio applied to the system's duration spaces
     */
    ///@{
    double m_drawingEstimate;
    int m_drawingEstimateRoom;
    bool m_drawingHasEstimateLimit;
    double m_drawingEstimateLimit;
    ///@}
};

} // namespace vrv

#endif

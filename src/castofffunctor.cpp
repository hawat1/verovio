/////////////////////////////////////////////////////////////////////////////
// Name:        castofffunctor.cpp
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-18: follow changes to MusicXML instrument names at system starts.
// Modified for Folio, 2026-12-18: use the clef and key in force at the first measure of a system.
// Modified for Folio, 2026-12: with breaksSmartPb, an encoded pb ends the system and starts a new page in smart mode.
// Modified for Folio, 2026-12: a scoreDef that sets only distances keeps the header width of cast-off.
// Modified for Folio, 2026-12: in smart mode, a system never starts inside a run of kept measures (new-system="no").
/////////////////////////////////////////////////////////////////////////////

#include "castofffunctor.h"

//----------------------------------------------------------------------------

#include "accid.h"
#include "bboxdevicecontext.h"
#include "clef.h"
#include "div.h"
#include "doc.h"
#include "editorial.h"
#include "ending.h"
#include "keyaccid.h"
#include "keysig.h"
#include "page.h"
#include "pageelement.h"
#include "pagemilestone.h"
#include "pages.h"
#include "pb.h"
#include "sb.h"
#include "scoreorpartelement.h"
#include "scoredef.h"
#include "staff.h"
#include "staffdef.h"
#include "view.h"
#include "vrv.h"
#include "system.h"

//----------------------------------------------------------------------------

namespace vrv {

//----------------------------------------------------------------------------
// CastOffSystemsFunctor
//----------------------------------------------------------------------------

FunctorCode CastOffSystemsFunctor::VisitDiv(Div *div)
{
    // If we have a previous a Measure or a Div in the System, add a new one
    if ((m_currentSystem->GetChildCount(MEASURE) > 0) || (m_currentSystem->GetChildCount(DIV)) > 0) {
        m_currentSystem = new System();
        m_page->AddChild(m_currentSystem);
    }

    div->MoveItselfTo(m_currentSystem);

    // Always add a System after an Div
    m_currentSystem = new System();
    m_page->AddChild(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

CastOffSystemsFunctor::CastOffSystemsFunctor(Page *page, Doc *doc, bool smart) : DocFunctor(doc)
{
    m_page = page;
    m_contentSystem = NULL;
    m_currentSystem = NULL;
    m_leftoverSystem = NULL;
    m_shift = 0;
    m_systemWidth = 0;
    m_currentScoreDefWidth = 0;
    m_smart = smart;
    m_pbBreak = false;
    m_runFirstMeasure = NULL;
    m_runFirstElement = NULL;
}

FunctorCode CastOffSystemsFunctor::VisitEditorialElement(EditorialElement *editorialElement)
{
    // Since the functor returns FUNCTOR_SIBLINGS we should never go lower than the system children
    assert(dynamic_cast<System *>(editorialElement->GetParent()));

    // Special case where we use the Relinquish method.
    // We want to move the editorial element to the currentSystem. However, we cannot use DetachChild
    // from the contentSystem because this screws up the iterator. Relinquish gives up
    // the ownership of the element - the contentSystem will be deleted afterwards.
    editorialElement = vrv_cast<EditorialElement *>(m_contentSystem->Relinquish(editorialElement->GetIdx()));
    assert(editorialElement);
    // move as pending since we want it at the beginning of the system in case of system break coming
    m_pendingElements.push_back(editorialElement);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitEnding(Ending *ending)
{
    // Since the functor returns FUNCTOR_SIBLINGS we should never go lower than the system children
    assert(dynamic_cast<System *>(ending->GetParent()));

    // Special case where we use the Relinquish method.
    // We want to move the ending to the currentSystem. However, we cannot use DetachChild
    // from the contentSystem because this screws up the iterator. Relinquish gives up
    // the ownership of the ending - the contentSystem will be deleted afterwards.
    ending = dynamic_cast<Ending *>(m_contentSystem->Relinquish(ending->GetIdx()));
    // move as pending since we want it at the beginning of the system in case of system break coming
    m_pendingElements.push_back(ending);

    return FUNCTOR_SIBLINGS;
}

// In an unbroken system each inline change already takes space in its source measure.
// A new line repeats the current clef and key. Time is printed only at a change. Use the
// same SMuFL font, accidental advances and margin options as the horizontal layout.
std::pair<int, int> CastOffSystemsFunctor::SignatureWidths(const ScoreDef *def) const
{
    View view;
    BBoxDeviceContext metrics(&view, 0, 0);
    metrics.SetResources(&m_doc->GetResources());
    int clefWidth = 0;
    int keyWidth = 0;
    const bool showHidden = m_doc->GetOptions()->m_showHidden.GetValue();
    for (const Object *entry : def->GetList()) {
        const StaffDef *staff = vrv_cast<const StaffDef *>(entry);
        if (IsTabType(staff->GetNotationtype())) continue;
        const int size = staff->HasScale() ? staff->GetScale() : 100;
        const int unit = m_doc->GetDrawingUnit(size);
        const auto margin = [this, unit](ClassId id) {
            return int(unit * (m_doc->GetLeftMargin(id) + m_doc->GetRightMargin(id)));
        };
        const Clef *clef = staff->GetCurrentClef();
        if (clef->HasShape() && (showHidden || clef->GetVisible() != BOOLEAN_false)) {
            const char32_t glyph = clef->GetClefGlyph(staff->GetNotationtype(), &m_doc->GetResources());
            if (glyph) clefWidth = std::max(clefWidth, m_doc->GetGlyphWidth(glyph, size, false) + margin(CLEF));
        }

        const KeySig *key = staff->GetCurrentKeySig();
        if (!showHidden && key->GetVisible() == BOOLEAN_false) continue;
        int right = 0;
        int x = 0;
        metrics.SetFont(m_doc->GetDrawingSmuflFont(size, false));
        for (const Object *item : key->GetList()) {
            const KeyAccid *accid = vrv_cast<const KeyAccid *>(item);
            const auto symbols = Accid::CreateSymbolStr(accid->GetAccid(), accid->GetEnclose(),
                staff->GetNotationtype(), &m_doc->GetResources(), accid->GetGlyphNum(), accid->GetGlyphName());
            for (char32_t symbol : symbols) {
                if (!m_doc->GetResources().GetGlyph(symbol)) continue;
                right = std::max(right, x + m_doc->GetGlyphRight(symbol, size, false));
                // DrawKeyAccid advances by the rounded text extent, not the truncated glyph advance.
                TextExtend extent;
                metrics.GetSmuflTextExtent(std::u32string(1, symbol), &extent);
                x += extent.m_width;
            }
            x += int(unit * TEMP_KEYSIG_STEP);
        }
        metrics.ResetFont();
        if (right) keyWidth = std::max(keyWidth, right + margin(KEYSIG));
    }
    return { clefWidth, keyWidth };
}

void CastOffSystemsFunctor::PrepareSystemHeaders(System *system)
{
    m_useHeaders = false;
    const bool changes = m_doc->GetOptions()->m_instrumentChanges.GetValue()
        && std::any_of(system->GetChildren().begin(), system->GetChildren().end(), [](const Object *child) {
               return child->Is(MEASURE) && !vrv_cast<const Measure *>(child)->GetPartDisplays().empty();
           });
    if (!m_doc->GetOptions()->m_systemHeaders.GetValue() && !changes) return;
    const Measure *first = vrv_cast<const Measure *>(system->GetFirst(MEASURE));
    if (!first) return;
    // On a cached layout the short label widths need not be available on the new System.
    // The measurements belong to the same unbroken layout as the cached measure widths.
    if (first->GetCachedHeaderWidth() != VRV_UNSET) {
        m_useHeaders = true;
        return;
    }

    // The caller opts both the complete score and its excerpts in together. A short
    // excerpt may contain no changes at all, just the signatures in force at its start.
    int clefWidth = 0;
    int keyWidth = 0;
    int labelWidth = system->GetDrawingAbbrLabelsWidth();
    System::LabelWidths labels;
    if (changes) labels = system->GetLabelWidths();
    for (Object *child : system->GetChildren()) {
        if (!child->Is(MEASURE)) continue;
        Measure *measure = vrv_cast<Measure *>(child);
        int inlineClef = 0;
        int inlineKey = 0;
        const ScoreDef *def = measure->GetDrawingScoreDef();
        if (def) {
            std::tie(clefWidth, keyWidth) = this->SignatureWidths(def);
            for (const Object *entry : def->GetList()) {
                const StaffDef *staff = vrv_cast<const StaffDef *>(entry);
                if (staff->DrawClef()) inlineClef = clefWidth;
                if (staff->DrawKeySig()) inlineKey = keyWidth;
            }
        }
        // Measure only the part that changed, then take the maximum including the other players.
        // A shorter replacement can move the left margin back as well as a longer one moving it out.
        if (changes && measure != first && !measure->GetPartDisplays().empty()) {
            View view;
            BBoxDeviceContext metrics(&view, 0, 0);
            metrics.SetResources(&m_doc->GetResources());
            for (const auto &display : measure->GetPartDisplays()) {
                if (!display.abbreviation) continue;
                Object *owner = display.Owner(system->GetDrawingScoreDef());
                if (!owner) continue;
                auto it = labels.find(owner->GetID());
                if (it == labels.end()) continue;
                auto &label = it->second;
                label.width = 0;
                if (display.abbreviation->empty()) continue;
                FontInfo font;
                font.SetFaceName(m_doc->GetResources().GetTextFont());
                font.SetPointSize(m_doc->GetDrawingTextFont(label.staffSize)->GetPointSize());
                metrics.SetFont(&font);
                TextExtend extent;
                metrics.GetTextExtent(*display.abbreviation, &extent, true);
                metrics.ResetFont();
                label.width = extent.m_width + label.space;
            }
            labelWidth = 0;
            for (const auto &entry : labels) labelWidth = std::max(labelWidth, entry.second.width);
        }
        // The first measure carries its entire header. Its full label width is needed once.
        const int width = (measure == first) ? system->GetDrawingLabelsWidth()
            : labelWidth + clefWidth - inlineClef + keyWidth - inlineKey;
        measure->SetCachedHeaderWidth(width);
    }
    m_useHeaders = true;
}

int CastOffSystemsFunctor::GetHeaderWidth(const Measure *candidate) const
{
    if (!m_useHeaders) return m_currentScoreDefWidth;
    // The actual first measure can change after moving a kept run or an overflow.
    const Measure *first = vrv_cast<const Measure *>(m_currentSystem->GetFirst(MEASURE));
    if (!first) {
        for (const Object *pending : m_pendingElements) {
            if (pending->Is(MEASURE)) return vrv_cast<const Measure *>(pending)->GetCachedHeaderWidth();
        }
        first = candidate;
    }
    const int width = first->GetCachedHeaderWidth();
    return width == VRV_UNSET ? m_currentScoreDefWidth : width;
}

FunctorCode CastOffSystemsFunctor::VisitMeasure(Measure *measure)
{
    const bool hasCache = measure->HasCachedHorizontalLayout();
    int overflow = hasCache ? measure->GetCachedOverflow() : measure->GetDrawingOverflow();
    int width = hasCache ? measure->GetCachedWidth() : measure->GetWidth();
    int drawingXRel = measure->GetDrawingXRel();

    Object *nextMeasure = m_contentSystem->GetNext(measure, MEASURE);
    const bool isLeftoverMeasure = ((NULL == nextMeasure) && m_doc->GetOptions()->m_breaksNoWidow.GetValue()
        && (m_doc->GetOptions()->m_breaks.GetValue() != BREAKS_encoded));
    // Folio: an encoded pb before this measure ended the system (see VisitPb)
    const bool pbBreak = m_pbBreak;
    m_pbBreak = false;
    if (m_currentSystem->GetChildCount() > 0) {
        // Folio: start the new system with this measure, whatever its width or overflow. It is never a leftover
        // system, which CastOffPagesFunctor could move back to the previous page.
        if (pbBreak) {
            m_currentSystem = new System();
            m_page->AddChild(m_currentSystem);
            m_shift = drawingXRel;
        }
        // We have overflowing content (dir, dynam, tempo) larger than 5 units, keep it as pending
        else if (overflow > (m_doc->GetDrawingUnit(100) * 5)) {
            measure = dynamic_cast<Measure *>(m_contentSystem->Relinquish(measure->GetIdx()));
            assert(measure);
            // move as pending since we want it not to be broken with the next measure
            m_pendingElements.push_back(measure);
            // continue
            return FUNCTOR_SIBLINGS;
        }
        // Break it if necessary
        // Folio: but not inside a run of kept measures (smart mode); BreakOutsideRun places that break itself
        else if ((drawingXRel + width + this->GetHeaderWidth(measure) - m_shift > m_systemWidth)
            && !this->BreakOutsideRun(measure, isLeftoverMeasure)) {
            m_currentSystem = new System();
            m_page->AddChild(m_currentSystem);
            m_shift = drawingXRel;
            // If last measure requires separate system - mark that system as leftover for the future CastOffPages call
            if (isLeftoverMeasure) {
                m_leftoverSystem = m_currentSystem;
            }
            for (Object *pendingElement : m_pendingElements) {
                if (pendingElement->Is(MEASURE)) {
                    Measure *firstPendingMeasure = vrv_cast<Measure *>(pendingElement);
                    assert(firstPendingMeasure);
                    m_shift = firstPendingMeasure->GetCachedXRel();
                    m_leftoverSystem = NULL;
                    // it has to be first measure
                    break;
                }
            }
        }
    }

    // Folio: the pending objects and the measure are placed together, and may start a run
    this->UpdateRun(measure);

    // First add all pending objects
    for (Object *pendingElement : m_pendingElements) {
        m_currentSystem->AddChild(pendingElement);
    }
    m_pendingElements.clear();

    // Special case where we use the Relinquish method.
    measure = dynamic_cast<Measure *>(m_contentSystem->Relinquish(measure->GetIdx()));
    assert(measure);
    m_currentSystem->AddChild(measure);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitPageElement(PageElement *pageElement)
{
    assert(m_page);
    pageElement->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd)
{
    assert(m_page);
    pageMilestoneEnd->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitPb(Pb *pb)
{
    // Folio: in smart mode with breaksSmartPb, an encoded page break ends the current system, and CastOffPagesFunctor
    // starts a new page with the system it leads. Otherwise it is kept like any other system element, as upstream.
    if (!m_smart || !m_doc->GetOptions()->m_breaksSmartPb.GetValue()) return this->VisitSystemElement(pb);

    // Measures kept pending for their overflowing content are placed with the measure that follows them. The page
    // break comes first, so place them now, on this system if the last of them fits, as VisitMeasure does.
    Measure *firstPendingMeasure = NULL;
    Measure *lastPendingMeasure = NULL;
    for (Object *pendingElement : m_pendingElements) {
        if (!pendingElement->Is(MEASURE)) continue;
        lastPendingMeasure = vrv_cast<Measure *>(pendingElement);
        if (!firstPendingMeasure) firstPendingMeasure = lastPendingMeasure;
    }
    if (lastPendingMeasure) {
        const int width = lastPendingMeasure->HasCachedHorizontalLayout() ? lastPendingMeasure->GetCachedWidth()
                                                                         : lastPendingMeasure->GetWidth();
        // Folio: not inside a run of kept measures; BreakOutsideRun places that break itself
        if ((lastPendingMeasure->GetDrawingXRel() + width + this->GetHeaderWidth(firstPendingMeasure) - m_shift > m_systemWidth)
            && !this->BreakOutsideRun(NULL, false)) {
            m_currentSystem = new System();
            m_page->AddChild(m_currentSystem);
            m_shift = firstPendingMeasure->GetCachedXRel();
        }
        this->UpdateRun(NULL);
        for (Object *pendingElement : m_pendingElements) {
            m_currentSystem->AddChild(pendingElement);
        }
        m_pendingElements.clear();
    }

    // The next measure starts a new system, unless this one has no measure yet (a page break at the start). The pb
    // waits, with what follows it, to lead that system.
    if (m_currentSystem->GetChildCount(MEASURE) > 0) m_pbBreak = true;
    pb = vrv_cast<Pb *>(m_contentSystem->Relinquish(pb->GetIdx()));
    assert(pb);
    m_pendingElements.push_back(pb);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitSb(Sb *sb)
{
    // Folio: after a pb that ends the system (breaksSmartPb), the sb waits with it to lead the next system
    if (m_pbBreak) return this->VisitSystemElement(sb);

    if (m_smart) {
        // Get the last measure of the currentSystem
        Measure *measure = dynamic_cast<Measure *>(m_currentSystem->GetChild(m_currentSystem->GetChildCount() - 1));
        if (measure != NULL) {
            // A cached measure may retain its absolute position on a previous drawing page.
            // Keep the threshold and shift in the unbroken layout's coordinates, like VisitMeasure.
            const int measureRightX = m_useHeaders && measure->HasCachedHorizontalLayout()
                ? this->GetCastOffXRel(measure) + measure->GetCachedWidth() - m_shift
                : measure->GetDrawingX() + measure->GetWidth() - m_shift;
            double smartSbThresh = m_doc->GetOptions()->m_breaksSmartSb.GetValue();
            if (measureRightX > m_systemWidth * smartSbThresh) {
                // Use this system break.
                m_currentSystem = new System();
                m_page->AddChild(m_currentSystem);
                m_shift += measureRightX;
            }
        }
    }
    // Keep the <sb> in the internal MEI, even if we're not using it to break the system.
    sb->MoveItselfTo(m_currentSystem);
    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitScoreDef(ScoreDef *scoreDef)
{
    // Since the functor returns FUNCTOR_SIBLINGS we should never go lower than the system children
    assert(dynamic_cast<System *>(scoreDef->GetParent()));

    // Special case where we use the Relinquish method.
    // We want to move the scoreDef to the currentSystem. However, we cannot use DetachChild
    // from the contentSystem because this screws up the iterator. Relinquish gives up
    // the ownership of the scoreDef - the contentSystem will be deleted afterwards.
    scoreDef = dynamic_cast<ScoreDef *>(m_contentSystem->Relinquish(scoreDef->GetIdx()));
    // move as pending since we want it at the beginning of the system in case of system break coming
    m_pendingElements.push_back(scoreDef);
    // This is not perfect since now the scoreDefWidth is the one of the intermediate scoreDefs (and not
    // the initial one - for this to be corrected, we would need two parameters, one for the current initial
    // scoreDef and one for the current that will be the initial one at the next system
    // Also, the abbr label (width) changes would not be taken into account
    // Folio: a scoreDef that sets only distances changes nothing in the next system's header, so it keeps its width
    if (!scoreDef->SetsDistancesOnly()) {
        m_currentScoreDefWidth = scoreDef->GetDrawingWidth() + m_contentSystem->GetDrawingAbbrLabelsWidth();
    }

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitSystem(System *system)
{
    // We are starting a new system we need to cast off
    m_contentSystem = system;
    // We also need to create a new target system and add it to the page
    System *targetSystem = new System();
    m_page->AddChild(targetSystem);
    m_currentSystem = targetSystem;

    this->PrepareSystemHeaders(system);
    m_shift = m_useHeaders ? 0 : -system->GetDrawingLabelsWidth();
    m_currentScoreDefWidth = m_page->m_drawingScoreDef.GetDrawingWidth() + system->GetDrawingAbbrLabelsWidth();
    m_pbBreak = false;
    m_runFirstMeasure = NULL;
    m_runFirstElement = NULL;

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffSystemsFunctor::VisitSystemEnd(System *system)
{
    if (m_pendingElements.empty()) return FUNCTOR_CONTINUE;

    // Otherwise add all pending objects
    for (Object *pendingElement : m_pendingElements) {
        m_currentSystem->AddChild(pendingElement);
    }
    m_pendingElements.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffSystemsFunctor::VisitSystemElement(SystemElement *systemElement)
{
    // Since the functor returns FUNCTOR_SIBLINGS we should never go lower than the system children
    assert(dynamic_cast<System *>(systemElement->GetParent()));

    // Special case where we use the Relinquish method.
    systemElement = dynamic_cast<SystemElement *>(m_contentSystem->Relinquish(systemElement->GetIdx()));
    // move as pending since we want it at the beginning of the system in case of system break coming
    m_pendingElements.push_back(systemElement);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffSystemsFunctor::VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd)
{
    // Since the functor returns FUNCTOR_SIBLINGS we should never go lower than the system children
    assert(dynamic_cast<System *>(systemMilestoneEnd->GetParent()));

    // Special case where we use the Relinquish method.
    // We want to move the milestone to the currentSystem. However, we cannot use DetachChild
    // from the contentSystem because this screws up the iterator. Relinquish gives up
    // the ownership of the milestone - the contentSystem will be deleted afterwards.
    systemMilestoneEnd = dynamic_cast<SystemMilestoneEnd *>(m_contentSystem->Relinquish(systemMilestoneEnd->GetIdx()));
    // End milestones are not added to the pending objects because we do not want them to be placed at the beginning of
    // the next system but only if the pending object array is empty (otherwise it will mess up the MEI tree)
    if (m_pendingElements.empty()) {
        m_currentSystem->AddChild(systemMilestoneEnd);
    }
    else {
        m_pendingElements.push_back(systemMilestoneEnd);
    }

    return FUNCTOR_SIBLINGS;
}

bool CastOffSystemsFunctor::IsKeptInRun(const Measure *measure) const
{
    assert(measure);

    if (!m_smart || !measure->IsKeptWithPrevious()) {
        return false;
    }
    // An ending's measures are placed one by one, like any others, but an ending is not part of a run: neither a
    // measure in one nor the measure right after one is kept (PrepareMilestonesFunctor sets the drawing ending)
    if (measure->GetDrawingEnding()) return false;
    // The content system still lists the measures already relinquished, so the previous one is found
    const Measure *previous = vrv_cast<const Measure *>(m_contentSystem->GetPrevious(measure, MEASURE));
    return (previous && !previous->GetDrawingEnding());
}

bool CastOffSystemsFunctor::BreakOutsideRun(Measure *measure, bool isLeftoverMeasure)
{
    if (!m_smart) return false;

    // The measures that would start the new system, in order: the pending ones (each tied to the next), then this one
    std::vector<Measure *> measures;
    for (Object *pendingElement : m_pendingElements) {
        if (pendingElement->Is(MEASURE)) measures.push_back(vrv_cast<Measure *>(pendingElement));
    }
    if (measure) measures.push_back(measure);
    // An ordinary break, unless the first of them is kept with the measure before it
    if (measures.empty() || !this->IsKeptInRun(measures.front())) {
        return false;
    }

    // The run starts on the current system, after its first measure: move it to a new system, from what was placed
    // with its first measure (a pending measure tied to it must not be left behind), with every element after it.
    // The current system keeps the measures before the run, and the pending elements follow the run.
    if (m_runFirstMeasure && (m_runFirstMeasure->GetParent() == m_currentSystem)
        && (m_currentSystem->GetFirst(MEASURE) != m_runFirstMeasure)) {
        int idx = m_currentSystem->GetChildIndex(m_runFirstElement);
        if (idx < 0) idx = m_currentSystem->GetChildIndex(m_runFirstMeasure);
        System *system = new System();
        m_page->AddChild(system);
        while (m_currentSystem->GetChildCount() > idx) {
            system->AddChild(m_currentSystem->DetachChild(idx));
        }
        m_currentSystem = system;
        m_shift = this->GetCastOffXRel(m_runFirstMeasure);
        // The moved run holds at least two measures, so it is never a leftover system. Defensive: every path that
        // reaches this point arrives with m_leftoverSystem already NULL, so no score depends on this assignment.
        m_leftoverSystem = NULL;
        return true;
    }

    // Otherwise the run already starts the current system (or an encoded break inside the run started it): its kept
    // measures stay on it, and justification compresses the system. The first measure after them that is not kept,
    // if any, starts the new system.
    Measure *next = NULL;
    for (int i = 1; i < (int)measures.size(); ++i) {
        if (!this->IsKeptInRun(measures.at(i))) {
            next = measures.at(i);
            break;
        }
    }
    if (!next) return true;

    // The pending elements up to the last measure before it, with the milestone ends right after that measure, stay
    // on the current system; the others (a scoreDef, an ending) lead the new system with it
    int stay = 0;
    for (int i = 0; i < (int)m_pendingElements.size(); ++i) {
        Object *pendingElement = m_pendingElements.at(i);
        if (pendingElement == next) break;
        if (pendingElement->Is(MEASURE) || (pendingElement->Is(SYSTEM_MILESTONE_END) && (stay == i))) {
            stay = i + 1;
        }
    }
    for (int i = 0; i < stay; ++i) {
        m_currentSystem->AddChild(m_pendingElements.at(i));
    }
    m_pendingElements.erase(m_pendingElements.begin(), m_pendingElements.begin() + stay);

    m_currentSystem = new System();
    m_page->AddChild(m_currentSystem);
    m_shift = this->GetCastOffXRel(next);
    // As for an ordinary break: the last measure alone on a new system is a leftover
    m_leftoverSystem = ((next == measure) && isLeftoverMeasure) ? m_currentSystem : NULL;
    return true;
}

void CastOffSystemsFunctor::UpdateRun(Measure *measure)
{
    if (!m_smart) return;

    Measure *firstMeasure = measure;
    for (Object *pendingElement : m_pendingElements) {
        if (pendingElement->Is(MEASURE)) {
            firstMeasure = vrv_cast<Measure *>(pendingElement);
            break;
        }
    }
    // Pending measures are tied to the measure after them, so what is placed together stays together: a kept first
    // measure joins it to the current run, and otherwise it starts a run
    if (!firstMeasure || this->IsKeptInRun(firstMeasure)) {
        return;
    }

    m_runFirstMeasure = firstMeasure;
    m_runFirstElement = m_pendingElements.empty() ? firstMeasure : m_pendingElements.front();
}

int CastOffSystemsFunctor::GetCastOffXRel(const Measure *measure) const
{
    assert(measure);

    return measure->HasCachedHorizontalLayout() ? measure->GetCachedXRel() : measure->GetDrawingXRel();
}

//----------------------------------------------------------------------------
// CastOffPagesFunctor
//----------------------------------------------------------------------------

CastOffPagesFunctor::CastOffPagesFunctor(Page *contentPage, Doc *doc, Page *currentPage) : DocFunctor(doc)
{
    m_contentPage = contentPage;
    m_currentPage = currentPage;
    m_firstCastOffPage = true;
    m_shift = VRV_UNSET;
    m_pageHeight = 0;
    m_pgHeadHeight = 0;
    m_pgFootHeight = 0;
    m_pgHead2Height = 0;
    m_pgFoot2Height = 0;
    m_leftoverSystem = NULL;
    m_breakAtPb = false;
}

FunctorCode CastOffPagesFunctor::VisitPageEnd(Page *page)
{
    if (m_pendingPageElements.empty()) return FUNCTOR_CONTINUE;

    // Otherwise add all pending objects
    for (Object *pendingElement : m_pendingPageElements) {
        m_currentPage->AddChild(pendingElement);
    }
    m_pendingPageElements.clear();

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffPagesFunctor::VisitPageElement(PageElement *pageElement)
{
    pageElement = dynamic_cast<PageElement *>(m_contentPage->Relinquish(pageElement->GetIdx()));
    assert(pageElement);
    // move as pending since we want it at the beginning of the page in case of system break coming
    m_pendingPageElements.push_back(pageElement);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffPagesFunctor::VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd)
{
    assert(m_currentPage);

    pageMilestoneEnd = dynamic_cast<PageMilestoneEnd *>(m_contentPage->Relinquish(pageMilestoneEnd->GetIdx()));
    // End milestones can be added to the page only if the pending list is empty
    // Otherwise we are going to mess up the order
    if (m_pendingPageElements.empty()) {
        m_currentPage->AddChild(pageMilestoneEnd);
    }
    else {
        m_pendingPageElements.push_back(pageMilestoneEnd);
    }

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffPagesFunctor::VisitScoreOrPartElement(ScoreOrPartElement *scoreOrPart)
{
    this->VisitPageElement(scoreOrPart);

    m_pgHeadHeight = scoreOrPart->m_drawingPgHeadHeight;
    m_pgFootHeight = scoreOrPart->m_drawingPgFootHeight;
    m_pgHead2Height = scoreOrPart->m_drawingPgHead2Height;
    m_pgFoot2Height = scoreOrPart->m_drawingPgFoot2Height;

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffPagesFunctor::VisitSystem(System *system)
{
    // Check if this is the first system
    if (m_shift == VRV_UNSET) {
        m_shift = system->GetDrawingYRel();
    }

    const int systemMaxPerPage = m_doc->GetOptions()->m_systemMaxPerPage.GetValue();
    const int systemChildCount = m_currentPage->GetChildCount(SYSTEM);
    // Folio: a system led by an encoded pb starts a new page, unless it is the first on the page
    const bool pbBreak = m_breakAtPb && (systemChildCount > 0) && this->IsLedByPb(system);
    if (pbBreak || (systemMaxPerPage && (systemMaxPerPage == systemChildCount))
        || ((systemChildCount > 0)
            && (m_shift - system->GetDrawingYRel() + system->GetHeight() > this->GetAvailableDrawingHeight()))) {
        // If this is the last system in the list, it doesn't fit the page and it's a leftover system (has just one
        // measure) => add the system content to the previous system
        Object *nextSystem = m_contentPage->GetNext(system, SYSTEM);
        Object *lastSystem = m_currentPage->GetLast(SYSTEM);
        if (!pbBreak && !nextSystem && lastSystem && (system == m_leftoverSystem)) {
            ArrayOfObjects &children = system->GetChildrenForModification();
            for (Object *child : children) {
                child->MoveItselfTo(lastSystem);
            }
            return FUNCTOR_SIBLINGS;
        }

        m_currentPage = new Page();
        assert(m_doc->GetPages());
        m_doc->GetPages()->AddChild(m_currentPage);
        m_shift = system->GetDrawingYRel();
        m_firstCastOffPage = false;
    }

    // First add all pending objects
    for (Object *pendingElement : m_pendingPageElements) {
        m_currentPage->AddChild(pendingElement);
    }
    m_pendingPageElements.clear();

    // Special case where we use the Relinquish method.
    // We want to move the system to the currentPage. However, we cannot use DetachChild
    // from the contentPage because this screws up the iterator. Relinquish gives up
    // the ownership of the system - the contentPage itself will be deleted afterwards.
    system = vrv_cast<System *>(m_contentPage->Relinquish(system->GetIdx()));
    assert(system);
    m_currentPage->AddChild(system);

    return FUNCTOR_SIBLINGS;
}

int CastOffPagesFunctor::GetAvailableDrawingHeight() const
{
    const int pageHeadAndFootHeight
        = m_firstCastOffPage ? (m_pgHeadHeight + m_pgFootHeight) : (m_pgHead2Height + m_pgFoot2Height);
    return m_pageHeight - pageHeadAndFootHeight;
}

bool CastOffPagesFunctor::IsLedByPb(const System *system) const
{
    for (const Object *child : system->GetChildren()) {
        if (child->Is(PB)) return true;
        // An ending or an editorial element can hold measures
        if (child->Is(MEASURE) || child->FindDescendantByType(MEASURE)) return false;
    }
    return false;
}

//----------------------------------------------------------------------------
// CastOffEncodingFunctor
//----------------------------------------------------------------------------

CastOffEncodingFunctor::CastOffEncodingFunctor(Doc *doc, Page *currentPage, bool usePages) : DocFunctor(doc)
{
    m_currentPage = currentPage;
    m_currentSystem = NULL;
    m_contentSystem = NULL;
    m_usePages = usePages;
}

FunctorCode CastOffEncodingFunctor::VisitDiv(Div *div)
{
    assert(m_currentSystem);
    div->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitEditorialElement(EditorialElement *editorialElement)
{
    // Only move editorial elements that are a child of the system
    if (editorialElement->GetParent() && editorialElement->GetParent()->Is(SYSTEM)) {
        assert(m_currentSystem);
        editorialElement->MoveItselfTo(m_currentSystem);
    }

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitEnding(Ending *ending)
{
    assert(m_currentSystem);
    ending->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitMeasure(Measure *measure)
{
    assert(m_currentSystem);
    measure->MoveItselfTo(m_currentSystem);

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffEncodingFunctor::VisitPageElement(PageElement *pageElement)
{
    assert(m_currentPage);
    pageElement->MoveItselfTo(m_currentPage);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd)
{
    if (pageMilestoneEnd->GetStart() && pageMilestoneEnd->GetStart()->IsScoreOrPartElement()) {
        // This is the end of a score, which means that the current system has to be added
        // to the current page
        assert(m_currentSystem);
        m_currentPage->AddChild(m_currentSystem);
        m_currentSystem = NULL;
    }

    assert(m_currentPage);
    pageMilestoneEnd->MoveItselfTo(m_currentPage);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitPb(Pb *pb)
{
    // We look if the current system has a pb or at least one measure, or the current page has at least a system
    // if yes, we assume that the <pb> is not the one at the beginning of the content.
    // This is not very robust but at least make it work when rendering a <mdiv> that does not start with a <pb> (which
    // we cannot force)
    if ((m_currentSystem->GetChildCount(PB) > 0) || (m_currentSystem->GetChildCount(MEASURE) > 0)
        || (m_currentPage->GetChildCount(SYSTEM) > 0)) {
        m_currentPage->AddChild(m_currentSystem);
        m_currentSystem = new System();
        if (m_usePages) {
            m_currentPage = new Page();
            assert(m_doc->GetPages());
            m_doc->GetPages()->AddChild(m_currentPage);
        }
    }

    assert(m_currentSystem);
    pb->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitSb(Sb *sb)
{
    // We look if the current system has at least one measure - if yes, we assume that the <sb>
    // is not the one at the beginning of the content (<mdiv>). This is not very robust but at least make it
    // work when rendering a <mdiv> that does not start with a <pb> or a <sb> (which we cannot enforce)
    if (m_currentSystem->GetChildCount(MEASURE) > 0 || m_currentSystem->GetChildCount(DIV) > 0) {
        m_currentPage->AddChild(m_currentSystem);
        m_currentSystem = new System();
    }

    assert(m_currentSystem);
    sb->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitScoreDef(ScoreDef *scoreDef)
{
    assert(m_currentSystem);
    scoreDef->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitStaff(Staff *staff)
{
    // Staff alignments must be reset, otherwise they would dangle whenever they belong to a deleted system
    staff->SetAlignment(NULL);
    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffEncodingFunctor::VisitSystem(System *system)
{
    // We are starting a new system we need to cast off
    m_contentSystem = system;
    // Create the new system but do not add it to the page yet.
    // It will be added when reaching a pb / sb or at the end of the score in PageMilestoneEnd::CastOffEncoding
    assert(!m_currentSystem);
    m_currentSystem = new System();

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffEncodingFunctor::VisitSystemElement(SystemElement *systemElement)
{
    assert(m_currentSystem);
    systemElement->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

//----------------------------------------------------------------------------
// UnCastOffFunctor
//----------------------------------------------------------------------------

UnCastOffFunctor::UnCastOffFunctor(Page *page) : Functor()
{
    m_page = page;
    m_currentSystem = NULL;
    m_resetCache = true;
}

FunctorCode UnCastOffFunctor::VisitFloatingObject(FloatingObject *floatingObject)
{
    floatingObject->SetCurrentFloatingPositioner(NULL);

    return FUNCTOR_SIBLINGS;
}

FunctorCode UnCastOffFunctor::VisitMeasure(Measure *measure)
{
    if (m_resetCache) {
        measure->ResetCachedXRel();
        measure->ResetCachedWidth();
        measure->ResetCachedOverflow();
    }

    return FUNCTOR_CONTINUE;
}

FunctorCode UnCastOffFunctor::VisitPageElement(PageElement *pageElement)
{
    pageElement->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode UnCastOffFunctor::VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd)
{
    if (pageMilestoneEnd->GetStart() && pageMilestoneEnd->GetStart()->IsScoreOrPartElement()) {
        // This is the end of a score, which means that nothing else should be added to
        // the current system and we set it to NULL;
        assert(m_currentSystem);
        m_currentSystem = NULL;
    }

    pageMilestoneEnd->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode UnCastOffFunctor::VisitScoreOrPartElement(ScoreOrPartElement *scoreOrPart)
{
    this->VisitPageElement(scoreOrPart);

    assert(!m_currentSystem);
    System *system = new System();
    m_currentSystem = system;
    m_page->AddChild(system);

    return FUNCTOR_SIBLINGS;
}

FunctorCode UnCastOffFunctor::VisitSystem(System *system)
{
    // Just move all the content of the system to the continuous one
    // Use the MoveChildrenFrom method that moves and relinquishes them
    // See Object::Relinquish
    m_currentSystem->MoveChildrenFrom(system);

    return FUNCTOR_CONTINUE;
}

//----------------------------------------------------------------------------
// CastOffToSelectionFunctor
//----------------------------------------------------------------------------

CastOffToSelectionFunctor::CastOffToSelectionFunctor(
    Page *page, Doc *doc, const std::string &start, const std::string &end)
    : DocFunctor(doc)
{
    m_page = page;
    m_contentSystem = NULL;
    m_currentSystem = NULL;
    m_start = start;
    m_end = end;
    m_isSelection = false;
}

FunctorCode CastOffToSelectionFunctor::VisitDiv(Div *div)
{
    assert(m_currentSystem);
    div->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitEditorialElement(EditorialElement *editorialElement)
{
    assert(m_currentSystem);
    editorialElement->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitMeasure(Measure *measure)
{
    const bool startSelection = !m_isSelection && (measure->GetID() == m_start);

    if (startSelection) {
        m_page = new Page();
        m_doc->GetPages()->AddChild(m_page);
        m_currentSystem = new System();
        m_page->AddChild(m_currentSystem);
        m_isSelection = true;
    }

    const bool endSelection = m_isSelection && (measure->GetID() == m_end);

    assert(m_currentSystem);
    measure->MoveItselfTo(m_currentSystem);

    if (endSelection) {
        m_page = new Page();
        m_doc->GetPages()->AddChild(m_page);
        m_currentSystem = new System();
        m_page->AddChild(m_currentSystem);
        m_isSelection = false;
    }

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitPageElement(PageElement *pageElement)
{
    assert(m_page);
    pageElement->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd)
{
    assert(m_page);
    pageMilestoneEnd->MoveItselfTo(m_page);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitScoreDef(ScoreDef *scoreDef)
{
    assert(m_currentSystem);
    scoreDef->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitSystem(System *system)
{
    // We are starting a new system we need to cast off
    m_contentSystem = system;
    // We also need to create a new target system and add it to the page
    System *targetSystem = new System();
    m_page->AddChild(targetSystem);
    m_currentSystem = targetSystem;

    return FUNCTOR_CONTINUE;
}

FunctorCode CastOffToSelectionFunctor::VisitSystemElement(SystemElement *systemElement)
{
    assert(m_currentSystem);
    systemElement->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

FunctorCode CastOffToSelectionFunctor::VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd)
{
    assert(m_currentSystem);
    systemMilestoneEnd->MoveItselfTo(m_currentSystem);

    return FUNCTOR_SIBLINGS;
}

} // namespace vrv

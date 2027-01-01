export interface Matrix6kPanelOptions {
  unitId?: string;
  locale?: 'es' | 'en';
  showHeaderBar?: boolean;
  showTabBar?: boolean;
  useRawBridge?: boolean;
  externalTelemetry?: boolean;
  browseTabLabel?: string;
  browseTabLabelEs?: string;
  brand?: Record<string, unknown>;
  onBrowserChange?: (state: unknown) => void;
  onOpenDrawer?: (opts: unknown) => void;
}

export declare class Matrix6kEnginePanel {
  constructor(container: HTMLElement, bridge: Record<string, unknown>, options?: Matrix6kPanelOptions);
  el: HTMLElement;
  syncFromBridge(): void;
  setParamVisual(key: string, value: number): void;
  setModulation(key: string, normDelta: number): void;
  setLocale(nextLoc: 'es' | 'en'): void;
  refreshBrowser(): void;
  destroy(): void;
}

export declare function createMatrix6kEnginePanel(
  container: HTMLElement,
  bridge: Record<string, unknown>,
  options?: Matrix6kPanelOptions,
): Matrix6kEnginePanel;
